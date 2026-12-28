#include <Components/AbsoluteAlpha.hpp>
#include <Components/AbsoluteRenderOffset.hpp>
#include <Components/AnimData.hpp>
#include <Components/Position.hpp>
#include <Components/University/CorridorBlock.hpp>
#include <Components/University/Desk.hpp>
#include <Components/University/DeskDecoration.hpp>
#include <Components/University/ObjectiveRoom.hpp>
#include <Components/University/Room.hpp>
#include <Components/University/RoomDoor.hpp>
#include <Components/University/WearLevel.hpp>
#include <Components/ZOrderValue.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <Factory/UniversityFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>

#include <entt/entity/registry.hpp>

#include <vector>

namespace Game::Factory::University
{

namespace
{

//! @brief Shift an entity's drawing by its sprite sheet's "render_offset", if it has one.
void apply_render_offset( entt::registry &reg, entt::entity entity, const Sprites::SpriteSheet &ss )
{
  if ( ss.render_offset() != sf::Vector2f{} ) reg.emplace_or_replace<Cmp::AbsoluteRenderOffset>( entity, ss.render_offset() );
}

} // namespace

entt::entity create_door(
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
  apply_render_offset( reg, door, Sys::SpriteStore::instance().get( sprite_key ) );
  if ( not open ) close_door( reg, door, reserved_sm, nullptr );
  return door;
}

void open_door(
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

void close_door(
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

void destroy_door(
    entt::registry &reg, entt::entity door, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh
)
{
  if ( not reg.valid( door ) ) return;
  open_door( reg, door, reserved_sm, npc_navmesh );
  if ( npc_navmesh ) npc_navmesh->remove( door, reg.get<Cmp::Position>( door ) );
  reg.destroy( door );
}

entt::entity create_desk(
    entt::registry &reg, entt::entity tile, std::size_t desk_idx, const std::optional<DeskDecoration> &decoration,
    const PathFinding::SpatialHashGridSharedPtr &reserved_sm
)
{
  const Cmp::Position pos_cmp = reg.get<Cmp::Position>( tile );
  const Sprites::SpriteSheet &ss_desk = Sys::SpriteStore::instance().get( Sys::SpriteKey( kDeskSprite ) );
  Obstacle::add_obstacle( reg, tile );
  Obstacle::decorate_obstacle( reg, tile, pos_cmp, ss_desk, desk_idx, ss_desk.zorder( desk_idx, pos_cmp.y() ) );
  apply_render_offset( reg, tile, ss_desk );
  if ( reserved_sm ) reserved_sm->insert( tile, pos_cmp );

  auto &desk_cmp = reg.emplace_or_replace<Cmp::University::Desk>( tile );
  if ( not decoration ) return tile;

  // a separate entity, so it sorts over the desk by its own (higher) RelativeZOrder and never blocks
  const Sprites::SpriteSheet &ss_decoration = Sys::SpriteStore::instance().get( decoration->sprite_key );
  const auto decoration_entt = reg.create();
  reg.emplace<Cmp::Position>( decoration_entt, pos_cmp );
  reg.emplace<Cmp::ZOrderValue>( decoration_entt, ss_decoration.zorder( decoration->sprite_idx, pos_cmp.y() ) );
  reg.emplace<Cmp::AbsoluteAlpha>( decoration_entt, 255 );
  reg.emplace<Cmp::AnimData>(
      decoration_entt,
      Cmp::AnimData::Config{
          .sprite_type = decoration->sprite_key,
          .frame_index_offset = decoration->sprite_idx,
          .enabled = true,
      }
  );
  reg.emplace<Cmp::University::DeskDecoration>( decoration_entt );
  apply_render_offset( reg, decoration_entt, ss_decoration );
  desk_cmp.decoration = decoration_entt;
  return tile;
}

void destroy_building( entt::registry &reg, const PathFinding::SpatialHashGridSharedPtr &reserved_sm )
{
  // copied out first: destroying a door changes the view being walked
  const auto door_view = reg.view<Cmp::University::RoomDoor>();
  const std::vector<entt::entity> doors( door_view.begin(), door_view.end() );
  for ( const auto door : doors )
  {
    destroy_door( reg, door, reserved_sm, nullptr );
  }
  const auto corridor_view = reg.view<Cmp::University::CorridorBlock>();
  reg.destroy( corridor_view.begin(), corridor_view.end() );
  const auto room_view = reg.view<Cmp::University::Room>();
  reg.destroy( room_view.begin(), room_view.end() );
  const auto objective_view = reg.view<Cmp::University::ObjectiveRoom>();
  reg.destroy( objective_view.begin(), objective_view.end() );
  const auto decoration_view = reg.view<Cmp::University::DeskDecoration>();
  reg.destroy( decoration_view.begin(), decoration_view.end() );
}

} // namespace Game::Factory::University
