#include <Components/AnimData.hpp>
#include <Components/Grave/PlantMultiBlock.hpp>
#include <Components/Grave/PlantSegment.hpp>
#include <Components/Loot.hpp>
#include <Components/Npc/NoPathFinding.hpp>
#include <Components/Player/NoPath.hpp>
#include <Components/Position.hpp>
#include <Components/UUID.hpp>
#include <Components/University/RoomDoor.hpp>
#include <Components/Village/Building.hpp>
#include <Components/Village/Path.hpp>
#include <Components/WorldTile.hpp>
#include <Components/ZOrderValue.hpp>
#include <Factory/PathfindingFactory.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Systems/Render/RenderPassTypes.hpp>
#include <Utils/Grid.hpp>
#include <Utils/University.hpp>

#include <unordered_set>

namespace Game::Factory::Pathfinding
{

PathFinding::SpatialHashGridSharedPtr create_npc_navmesh( entt::registry &reg )
{

  // first pass: find all navigable positions
  PathFinding::SpatialHashGridSharedPtr pathfinding_navmesh = std::make_shared<PathFinding::SpatialHashGrid>();
  for ( auto [pos_entt, pos_cmp] : reg.view<Cmp::Position>().each() )
  {
    pathfinding_navmesh->insert( pos_entt, pos_cmp );
  }
  // second pass: If we find any position with a Cmp::Npc::NoPathFinding then that invalidates the entire bucket at that position.
  for ( auto [pos_entt, pos_cmp] : reg.view<Cmp::Position>().each() )
  {
    if ( reg.all_of<Cmp::Npc::NoPathFinding>( pos_entt ) ) { pathfinding_navmesh->remove_all( pos_cmp ); }
  }
  return pathfinding_navmesh;
}

PathFinding::SpatialHashGridSharedPtr create_ghost_navmesh( entt::registry &reg )
{
  // first pass: find all navigable positions
  PathFinding::SpatialHashGridSharedPtr pathfinding_navmesh = std::make_shared<PathFinding::SpatialHashGrid>();
  for ( auto [pos_entt, pos_cmp] : reg.view<Cmp::Position>().each() )
  {
    pathfinding_navmesh->insert( pos_entt, pos_cmp );
  }
  // identify rowan segments via the UUID
  std::unordered_set<Cmp::UUID> rowan_uuids;
  for ( auto [mb_entt, mb_cmp, anim_cmp, uuid_cmp] : reg.view<Cmp::PlantMultiBlock, Cmp::AnimData, Cmp::UUID>().each() )
  {
    if ( anim_cmp.m_sprite_type == "sprite.item.plant.rowan" ) { rowan_uuids.insert( uuid_cmp ); }
  }

  // second pass: If we find any position with a Cmp::Npc::NoPathFinding then that invalidates the entire bucket at that position.
  for ( auto [pos_entt, pos_cmp] : reg.view<Cmp::Position>().each() )
  {
    if ( not reg.all_of<Cmp::Npc::NoPathFinding>( pos_entt ) ) continue;

    // Allow ghosts to pass through rowan trees
    if ( reg.all_of<Cmp::PlantSegment>( pos_entt ) )
    {
      auto *seg_uuid_cmp = reg.try_get<Cmp::UUID>( pos_entt );
      if ( seg_uuid_cmp and rowan_uuids.contains( *seg_uuid_cmp ) ) continue;
    }
    pathfinding_navmesh->remove_all( pos_cmp );
  }
  return pathfinding_navmesh;
}

PathFinding::SpatialHashGridSharedPtr create_player_navmesh( entt::registry &reg )
{
  // Index only the blocking obstacles so is_valid_move can do a spatial lookup
  // instead of scanning every NoPath entity in the scene.
  PathFinding::SpatialHashGridSharedPtr player_navmesh = std::make_shared<PathFinding::SpatialHashGrid>();
  for ( auto [pos_entt, pos_cmp] : reg.view<Cmp::Player::NoPath, Cmp::Position>().each() )
  {
    player_navmesh->insert( pos_entt, pos_cmp );
  }
  return player_navmesh;
}

PathFinding::SpatialHashGridSharedPtr create_open_navmesh( entt::registry &reg )
{
  // create a navmesh for uninhibited pathfinding
  PathFinding::SpatialHashGridSharedPtr open_navmesh = std::make_shared<PathFinding::SpatialHashGrid>();
  for ( auto [pos_entt, pos_cmp] : reg.view<Cmp::Position>().each() )
  {
    open_navmesh->insert( pos_entt, pos_cmp );
  }
  return open_navmesh;
}

PathFinding::SpatialHashGridSharedPtr create_village_watchman_navmesh( entt::registry &reg )
{
  PathFinding::SpatialHashGridSharedPtr navmesh = std::make_shared<PathFinding::SpatialHashGrid>();
  for ( auto [pos_entt, pos_cmp] : reg.view<Cmp::Position>().each() )
  {
    if ( reg.any_of<Cmp::Village::Path, Cmp::Village::Building::Floor>( pos_entt ) ) { navmesh->insert( pos_entt, pos_cmp ); }
  }
  // as create_npc_navmesh: any Cmp::Npc::NoPathFinding invalidates the entire bucket at its position
  for ( auto [pos_entt, pos_cmp] : reg.view<Cmp::Position>().each() )
  {
    if ( reg.all_of<Cmp::Npc::NoPathFinding>( pos_entt ) ) { navmesh->remove_all( pos_cmp ); }
  }
  return navmesh;
}

PathFinding::SpatialHashGridSharedPtr create_university_watchman_navmesh( entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm )
{
  PathFinding::SpatialHashGridSharedPtr navmesh = create_npc_navmesh( reg );
  // the authored rooms (e.g. the final room) and their doorways are off limits: no patrols, no chases inside
  for ( auto [pos_entt, pos_cmp] : reg.view<Cmp::Position>().each() )
  {
    if ( Utils::University::is_objective_at( reg, building_sm, Utils::Grid::px_to_cell( pos_cmp.getCenter() ) ) ) { navmesh->remove_all( pos_cmp ); }
  }
  // the room doorways, through closed doors too: the Watchman is held at the door by pathfind_toward() until it is open
  // or knocked down. The world tile keeps the cell walkable once the door is gone
  for ( auto [door_entt, door_cmp, door_pos_cmp] : reg.view<Cmp::University::RoomDoor, Cmp::Position>().each() )
  {
    if ( reg.valid( door_cmp.tile ) ) navmesh->insert( door_cmp.tile, door_pos_cmp );
  }
  return navmesh;
}

PathFinding::SpatialHashGridSharedPtr create_world_tile_grid( entt::registry &reg )
{
  PathFinding::SpatialHashGridSharedPtr world_tile_grid = std::make_shared<PathFinding::SpatialHashGrid>();
  for ( auto [pos_entt, pos_cmp] : reg.view<Cmp::WorldTile, Cmp::Position>().each() )
  {
    world_tile_grid->insert( pos_entt, pos_cmp );
  }
  return world_tile_grid;
}

void populate_render_position_grid( entt::registry &reg, PathFinding::SpatialHashGrid &render_position_grid )
{
  render_position_grid.clear();

  // Movers are excluded because RenderGameSystem::queue_positioned() scans them separately every frame;
  // multiblock roots are excluded because they already get their own dedicated z-order pass.
  auto static_render_view = reg.view<Cmp::Position, Cmp::AnimData, Cmp::ZOrderValue>( Sys::RenderPass::exclude<
                                                                                      Sys::RenderPass::Movers,
                                                                                      Sys::RenderPass::MultiBlockRoots> );
  for ( auto entity : static_render_view )
  {
    const auto &pos_cmp = static_render_view.get<Cmp::Position>( entity );
    render_position_grid.insert( entity, pos_cmp );
  }
}

PathFinding::SpatialHashGridSharedPtr create_loot_grid( entt::registry &reg )
{
  PathFinding::SpatialHashGridSharedPtr loot_grid = std::make_shared<PathFinding::SpatialHashGrid>();
  for ( auto [loot_entt, loot_cmp, pos_cmp] : reg.view<Cmp::Loot, Cmp::Position>().each() )
  {
    loot_grid->insert( loot_entt, pos_cmp );
  }
  return loot_grid;
}

PathFinding::SpatialHashGridSharedPtr create_render_position_grid( entt::registry &reg )
{
  PathFinding::SpatialHashGridSharedPtr render_position_grid = std::make_shared<PathFinding::SpatialHashGrid>();
  populate_render_position_grid( reg, *render_position_grid );
  return render_position_grid;
}

} // namespace Game::Factory::Pathfinding