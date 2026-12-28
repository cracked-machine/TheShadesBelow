#include <Components/AbsoluteRenderOffset.hpp>
#include <Components/Position.hpp>
#include <Components/University/RoomDoor.hpp>
#include <Components/University/WearLevel.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <Factory/UniversityDoorFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>

#include <entt/entity/registry.hpp>

namespace Game::Factory::UniversityDoor
{

entt::entity create(
    entt::registry &reg, sf::Vector2i cell, entt::entity tile, const Sys::SpriteKey &sprite_key, bool open,
    const PathFinding::SpatialHashGridSharedPtr &reserved_sm
)
{
  const auto door = reg.create();
  reg.emplace_or_replace<Cmp::Position>( door, Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF );
  // created open, then closed the same way the player closes it
  reg.emplace_or_replace<Cmp::University::RoomDoor>(
      door,
      Cmp::University::RoomDoor{
          .open = true,
          .sprite_idx = 0,
          .sprite_key = sprite_key,
          .tile = tile,
      }
  );
  reg.emplace_or_replace<Cmp::University::WearLevel>( door );
  reg.emplace_or_replace<Cmp::AbsoluteRenderOffset>( door, Cmp::University::RoomDoor::kRenderOffset );
  if ( not open ) close( reg, door, reserved_sm, nullptr );
  return door;
}

void open(
    entt::registry &reg, entt::entity door, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh
)
{
  auto *door_cmp = reg.try_get<Cmp::University::RoomDoor>( door );
  if ( not door_cmp ) return;
  if ( door_cmp->open ) return;
  door_cmp->open = true;
  Obstacle::remove_obstacle( reg, door, Obstacle::DeleteExtras::No, reserved_sm );
  if ( npc_navmesh and reg.valid( door_cmp->tile ) ) npc_navmesh->insert( door_cmp->tile, reg.get<Cmp::Position>( door ) );
}

void close(
    entt::registry &reg, entt::entity door, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh
)
{
  auto *door_cmp = reg.try_get<Cmp::University::RoomDoor>( door );
  if ( not door_cmp ) return;
  if ( not door_cmp->open ) return;
  door_cmp->open = false;
  const Cmp::Position pos_cmp = reg.get<Cmp::Position>( door );
  const Sprites::SpriteSheet &ss_door = Sys::SpriteStore::instance().get( door_cmp->sprite_key );
  Obstacle::add_obstacle( reg, door );
  Obstacle::decorate_obstacle( reg, door, pos_cmp, ss_door, door_cmp->sprite_idx, ss_door.zorder( door_cmp->sprite_idx, pos_cmp.y() ) );
  if ( reserved_sm ) reserved_sm->insert( door, pos_cmp );
  if ( npc_navmesh ) npc_navmesh->remove_all( pos_cmp );
}

void destroy(
    entt::registry &reg, entt::entity door, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh
)
{
  if ( not reg.valid( door ) ) return;
  open( reg, door, reserved_sm, npc_navmesh );
  if ( npc_navmesh ) npc_navmesh->remove( door, reg.get<Cmp::Position>( door ) );
  reg.destroy( door );
}

} // namespace Game::Factory::UniversityDoor
