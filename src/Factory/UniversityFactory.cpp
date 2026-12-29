#include <Components/AbsoluteAlpha.hpp>
#include <Components/AbsoluteRenderOffset.hpp>
#include <Components/AnimData.hpp>
#include <Components/Obstacle.hpp>
#include <Components/ObstacleCap.hpp>
#include <Components/Position.hpp>
#include <Components/SelectedPosition.hpp>
#include <Components/UUID.hpp>
#include <Components/University/Apparatus.hpp>
#include <Components/University/ApparatusMultiBlock.hpp>
#include <Components/University/ApparatusSegment.hpp>
#include <Components/University/CorridorBlock.hpp>
#include <Components/University/Desk.hpp>
#include <Components/University/DeskDecoration.hpp>
#include <Components/University/ObjectiveRoom.hpp>
#include <Components/University/PassageKeyChest.hpp>
#include <Components/University/Room.hpp>
#include <Components/University/RoomDoor.hpp>
#include <Components/University/SecretPassage.hpp>
#include <Components/University/SecretPassageDoor.hpp>
#include <Components/University/TntBarrel.hpp>
#include <Components/University/Wall.hpp>
#include <Components/University/WearLevel.hpp>
#include <Components/WorldTile.hpp>
#include <Components/ZOrderValue.hpp>
#include <Factory/MultiblockFactory.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <Factory/UniversityFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/Stores/ApparatusStore.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>

#include <entt/entity/registry.hpp>

#include <string_view>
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

//! @brief Turn a world tile into a blocking storage tile drawn with the given sprite, and add it to the reserved grid.
void make_storage_tile( entt::registry &reg, entt::entity tile, std::string_view sprite, const PathFinding::SpatialHashGridSharedPtr &reserved_sm )
{
  const Cmp::Position pos_cmp = reg.get<Cmp::Position>( tile );
  const Sprites::SpriteSheet &ss = Sys::SpriteStore::instance().get( Sys::SpriteKey( sprite ) );
  Obstacle::add_obstacle( reg, tile );
  Obstacle::decorate_obstacle( reg, tile, pos_cmp, ss, 0, ss.zorder( 0, pos_cmp.y() ) );
  apply_render_offset( reg, tile, ss );
  if ( reserved_sm ) reserved_sm->insert( tile, pos_cmp );
}

//! @brief Add a tile to a navmesh, if there is one.
void add_to_navmesh( entt::registry &reg, entt::entity tile, const PathFinding::SpatialHashGridSharedPtr &navmesh )
{
  if ( navmesh ) navmesh->insert( tile, reg.get<Cmp::Position>( tile ) );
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

void destroy_desk(
    entt::registry &reg, entt::entity desk, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh
)
{
  if ( not reg.valid( desk ) ) return;
  const auto *desk_cmp = reg.try_get<Cmp::University::Desk>( desk );
  if ( not desk_cmp ) return;
  if ( reg.valid( desk_cmp->decoration ) ) reg.destroy( desk_cmp->decoration );

  // back to a plain world tile: the floor mesh already draws the floor under it
  Obstacle::remove_obstacle( reg, desk, Obstacle::DeleteExtras::No, reserved_sm );
  reg.remove<Cmp::AbsoluteRenderOffset>( desk );
  reg.remove<Cmp::University::Desk>( desk );
  if ( npc_navmesh ) npc_navmesh->insert( desk, reg.get<Cmp::Position>( desk ) );
}

entt::entity create_tnt_barrel( entt::registry &reg, entt::entity tile, const PathFinding::SpatialHashGridSharedPtr &reserved_sm )
{
  make_storage_tile( reg, tile, kTntBarrelSprite, reserved_sm );
  reg.emplace_or_replace<Cmp::University::TntBarrel>( tile );
  return tile;
}

entt::entity create_passage_key_chest( entt::registry &reg, entt::entity tile, const PathFinding::SpatialHashGridSharedPtr &reserved_sm )
{
  make_storage_tile( reg, tile, kPassageKeyChestSprite, reserved_sm );
  reg.emplace_or_replace<Cmp::University::PassageKeyChest>( tile );
  return tile;
}

void destroy_storage(
    entt::registry &reg, entt::entity tile, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &watchman_navmesh
)
{
  if ( not reg.valid( tile ) ) return;
  auto *chest_cmp = reg.try_get<Cmp::University::PassageKeyChest>( tile );
  auto *barrel_cmp = reg.try_get<Cmp::University::TntBarrel>( tile );
  if ( not chest_cmp and not barrel_cmp ) return;
  // it stays tagged, opened, see Cmp::University::PassageKeyChest::opened and Cmp::University::TntBarrel::opened
  if ( chest_cmp ) chest_cmp->opened = true;
  if ( barrel_cmp ) barrel_cmp->opened = true;

  // back to a plain world tile: the floor mesh already draws the floor under it
  Obstacle::remove_obstacle( reg, tile, Obstacle::DeleteExtras::No, reserved_sm );
  reg.remove<Cmp::AbsoluteRenderOffset>( tile );
  add_to_navmesh( reg, tile, npc_navmesh );
  add_to_navmesh( reg, tile, watchman_navmesh );
}

entt::entity create_secret_passage( entt::registry &reg, const sf::IntRect &interior, const std::array<SecretPassageEnd, 2> &ends )
{
  const auto passage = reg.create();
  auto &passage_cmp = reg.emplace<Cmp::University::SecretPassage>( passage );
  passage_cmp.interior = interior;
  for ( std::size_t i = 0; i < ends.size(); ++i )
  {
    auto &end_cmp = passage_cmp.ends.at( i );
    end_cmp.cells = ends.at( i ).cells;
    end_cmp.doors = ends.at( i ).doors;
    for ( const auto door : end_cmp.doors )
    {
      reg.emplace_or_replace<Cmp::University::SecretPassageDoor>(
          door,
          Cmp::University::SecretPassageDoor{
              .passage = passage,
              .end = i,
          }
      );
    }
  }
  return passage;
}

void open_secret_end( entt::registry &reg, entt::entity passage, std::size_t end, const SecretPassageGrids &grids )
{
  auto *passage_cmp = reg.try_get<Cmp::University::SecretPassage>( passage );
  if ( not passage_cmp or end >= passage_cmp->ends.size() or passage_cmp->ends.at( end ).open ) return;
  auto &end_cmp = passage_cmp->ends.at( end );
  end_cmp.open = true;
  end_cmp.fuse.reset();

  for ( const auto door : end_cmp.doors )
  {
    if ( not reg.valid( door ) ) continue;
    if ( const auto *uuid_cmp = reg.try_get<Cmp::UUID>( door ) )
    {
      // before remove_obstacle(), which destroys everything sharing the door's UUID
      const Cmp::UUID uuid = *uuid_cmp;
      Obstacle::remove_dig_cracks( reg, uuid );
      if ( grids.building_sm )
      {
        for ( auto [cap_entt, cap_cmp, cap_uuid_cmp, cap_pos_cmp] : reg.view<Cmp::ObstacleCap, Cmp::UUID, Cmp::Position>().each() )
        {
          if ( cap_uuid_cmp == uuid ) grids.building_sm->remove( cap_entt, cap_pos_cmp );
        }
      }
    }
    Obstacle::remove_obstacle( reg, door, Obstacle::DeleteExtras::Yes, grids.reserved_sm );
    // it stays a Cmp::University::SecretPassageDoor, see there
    reg.remove<Cmp::University::Wall, Cmp::SelectedPosition>( door );
    add_to_navmesh( reg, door, grids.npc_navmesh );
    add_to_navmesh( reg, door, grids.watchman_navmesh );
  }
}

entt::entity create_apparatus(
    entt::registry &reg, const Sys::ApparatusKey &type, sf::Vector2i cell, entt::entity room,
    const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &world_tile_sm
)
{
  const auto &config = Sys::ApparatusStore::instance().get( type );
  const Sprites::SpriteSheet &ss = Sys::SpriteStore::instance().get( config.sprite );
  const sf::Vector2f position = Utils::Grid::cell_to_px( cell );
  // drawn by its bottom row, unless the sprite sheet says otherwise (0 = use the sprite sheet's)
  const bool sheet_has_zorder = ss.zorder( 0, position.y ) != position.y;
  const float zorder = sheet_has_zorder ? 0.f : position.y + ss.sprite_size().y - Constants::kGridSizePxF.y;
  const auto [root_entt, segments] = Multiblock::add_multiblock_with_segments<
      Cmp::University::ApparatusMultiBlock,
      Cmp::University::ApparatusSegment>( reg, position, ss, 0, zorder, reserved_sm.get(), world_tile_sm.get() );
  reg.emplace<Cmp::AbsoluteAlpha>( root_entt, 255 );
  reg.emplace<Cmp::University::Apparatus>(
      root_entt,
      Cmp::University::Apparatus{
          .type = type,
          .room = room,
      }
  );
  apply_render_offset( reg, root_entt, ss );
  return root_entt;
}

void destroy_apparatus( entt::registry &reg, entt::entity apparatus, const PathFinding::SpatialHashGridSharedPtr &reserved_sm )
{
  if ( not reg.valid( apparatus ) ) return;
  if ( const auto *apparatus_cmp = reg.try_get<Cmp::University::Apparatus>( apparatus ); apparatus_cmp and reg.valid( apparatus_cmp->overlay ) )
  {
    reg.destroy( apparatus_cmp->overlay );
  }
  if ( const auto *uuid_cmp = reg.try_get<Cmp::UUID>( apparatus ) )
  {
    // copied out first: destroying a segment changes the view being walked
    std::vector<entt::entity> segments;
    for ( auto [segment_entt, segment_cmp, segment_uuid_cmp] : reg.view<Cmp::University::ApparatusSegment, Cmp::UUID>().each() )
    {
      if ( segment_uuid_cmp == *uuid_cmp ) segments.push_back( segment_entt );
    }
    for ( const auto segment_entt : segments )
    {
      const Cmp::Position pos_cmp = reg.get<Cmp::Position>( segment_entt );
      reg.destroy( segment_entt );
      if ( not reserved_sm ) continue;
      reserved_sm->remove( segment_entt, pos_cmp );
      // the multiblock reserved the plain world tile under each segment too
      std::vector<entt::entity> tiles;
      for ( const auto entity : reserved_sm->at( pos_cmp ) )
      {
        if ( reg.valid( entity ) and reg.all_of<Cmp::WorldTile>( entity ) and not reg.all_of<Cmp::Obstacle>( entity ) ) tiles.push_back( entity );
      }
      for ( const auto tile : tiles )
      {
        reserved_sm->remove( tile, pos_cmp );
      }
    }
  }
  reg.destroy( apparatus );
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
  const auto passage_view = reg.view<Cmp::University::SecretPassage>();
  reg.destroy( passage_view.begin(), passage_view.end() );
  // the doors themselves are walls on world tiles, left alone: only their tie to the passage goes
  reg.clear<Cmp::University::SecretPassageDoor>();
  const auto decoration_view = reg.view<Cmp::University::DeskDecoration>();
  reg.destroy( decoration_view.begin(), decoration_view.end() );
  const auto apparatus_view = reg.view<Cmp::University::Apparatus>();
  const std::vector<entt::entity> apparatus_list( apparatus_view.begin(), apparatus_view.end() );
  for ( const auto apparatus : apparatus_list )
  {
    destroy_apparatus( reg, apparatus, reserved_sm );
  }
}

} // namespace Game::Factory::University
