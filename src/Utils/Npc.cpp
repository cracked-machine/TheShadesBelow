#include <Components/AnimData.hpp>
#include <Components/Direction.hpp>
#include <Components/LerpPosition.hpp>
#include <Components/Npc/AvoidsSpawn.hpp>
#include <Components/Npc/Drknox.hpp>
#include <Components/Npc/Footprint.hpp>
#include <Components/Npc/GrassSlowdown.hpp>
#include <Components/Npc/LerpSpeed.hpp>
#include <Components/Npc/MoveCompass.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Npc/SpawnedBy.hpp>
#include <Components/Npc/Watchman.hpp>
#include <Components/Position.hpp>
#include <Components/UUID.hpp>
#include <PathFinding/AStar.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/Render/RenderSystem.hpp>
#include <Systems/Stores/StoreKey.hpp>
#include <Utils/Collision.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Npc.hpp>
#include <Utils/Optimizations.hpp>
#include <Utils/Player.hpp>
#include <Utils/University.hpp>
#include <Utils/Utils.hpp>

#include <algorithm>
#include <cmath>
#include <entt/entity/fwd.hpp>
#include <functional>
#include <source_location>
#include <span>
#include <spdlog/spdlog.h>
#include <stdexcept>

namespace Game::Utils::Npc
{

bool next_cells_occupied( entt::registry &reg, entt::entity npc_entity, const Cmp::Npc::Footprint &footprint, sf::Vector2f next_position )
{
  const auto snap = []( const Cmp::Position &cell ) { return Utils::snap_to_grid( cell.position, Utils::Rounding::TOWARDS_ZERO ); };

  // Dr Knox and the Watchmen pass through each other, so a Watchman on the path can't stall his flight
  const bool is_knox = reg.all_of<Cmp::Npc::Drknox>( npc_entity );
  const bool is_watchman = reg.all_of<Cmp::Npc::Watchman>( npc_entity );

  for ( auto [other_entt, other_npc_cmp, other_pos_cmp] : reg.view<Cmp::Npc::NPC, Cmp::Position>().each() )
  {
    if ( other_entt == npc_entity ) continue;
    if ( is_knox and reg.all_of<Cmp::Npc::Watchman>( other_entt ) ) continue;
    if ( is_watchman and reg.all_of<Cmp::Npc::Drknox>( other_entt ) ) continue;

    const auto *other_footprint = reg.try_get<Cmp::Npc::Footprint>( other_entt );
    if ( other_footprint and not other_footprint->collides() ) continue;

    const auto *other_lerp_cmp = reg.try_get<Cmp::LerpPosition>( other_entt );
    const sf::Vector2f other_pos = other_lerp_cmp ? other_lerp_cmp->m_target : other_pos_cmp.position;

    const auto is_other_cell = [&]( const Cmp::Position &cell )
    {
      const auto next_cell = snap( cell );
      if ( not other_footprint ) return snap( Cmp::Position( other_pos, Constants::kGridSizePxF ) ) == next_cell;
      return std::ranges::any_of( other_footprint->world_cells( other_pos ),
                                  [&]( const Cmp::Position &other_cell ) { return snap( other_cell ) == next_cell; } );
    };
    if ( std::ranges::any_of( footprint.world_cells( next_position ), is_other_cell ) ) return true;
  }
  return false;
}

int count_spawned_by( entt::registry &reg, const Cmp::UUID &source_uuid )
{
  int instances = 0;
  for ( auto [npc_entt, npc_cmp, spawned_by_cmp] : reg.view<Cmp::Npc::NPC, Cmp::Npc::SpawnedBy>().each() )
  {
    if ( spawned_by_cmp.m_source == source_uuid ) ++instances;
  }
  return instances;
}

Sys::SpriteKey get_sprite_type( entt::registry &reg, entt::entity npc_entt, std::source_location loc )
{
  auto loc_data = std::string( loc.file_name() ) + ":" + std::to_string( loc.line() ) + " - ";
  auto *anim_cmp = reg.try_get<Cmp::AnimData>( npc_entt );
  if ( not anim_cmp )
    throw std::runtime_error( loc_data + "Could not get AnimData component from " + std::to_string( static_cast<uint32_t>( npc_entt ) ) );
  return anim_cmp->m_sprite_type;
}

std::optional<sf::FloatRect> collision_bounds( entt::registry &reg, entt::entity npc_entt )
{
  const auto &npc_pos = reg.get<Cmp::Position>( npc_entt );
  // NPCs created outside Factory::Npc::create_npc (e.g. the shadow hand) have no footprint: all of them collides
  const auto *footprint = reg.try_get<Cmp::Npc::Footprint>( npc_entt );
  if ( not footprint ) return sf::FloatRect( npc_pos );
  if ( not footprint->collides() ) return std::nullopt;
  return footprint->bounds( npc_pos.position );
}

PathfindResult pathfind_toward( entt::registry &reg, PathFinding::SpatialHashGrid &navmesh, const Cmp::Position &target_pos, entt::entity npc_entity,
                                bool target_in_spawn, bool target_illuminated, bool always_pathfind, const Utils::Collision::LightSources *lights,
                                bool closest_if_unreachable )
{
  if ( not reg.all_of<Cmp::AnimData>( npc_entity ) ) return PathfindResult::Blocked;

  auto *npc_pos_cmp = reg.try_get<Cmp::Position>( npc_entity );
  if ( not npc_pos_cmp ) return PathfindResult::Blocked;

  // only pathfind when NPC is in the current view/screen - except wisps - they need to pathfind at all times.
  if ( not always_pathfind and not Utils::is_visible_in_view( Sys::RenderSystem::get_world_view(), *npc_pos_cmp ) )
  {
    reg.emplace_or_replace<Cmp::Direction>( npc_entity, Cmp::Direction( { 0.0, 0.0 } ) );
    return PathfindResult::Blocked;
  }

  // NPCs that can't move (e.g. the shadow hand, which has its own movement) have nothing to pathfind
  auto *npc_lerp_speed_cmp = reg.try_get<Cmp::Npc::LerpSpeed>( npc_entity );
  if ( not npc_lerp_speed_cmp ) return PathfindResult::Blocked;

  // don't intterupt NPC mid-lerp or it causes indecisive pathfinding
  auto *npc_lerp_pos_cmp = reg.try_get<Cmp::LerpPosition>( npc_entity );
  if ( npc_lerp_pos_cmp and npc_lerp_pos_cmp->m_lerp_factor < 1.0f ) return PathfindResult::Blocked;

  // which neighbouring cells the NPC may step to, see "movement": { "compass" } in npc.json
  const auto *compass_cmp = reg.try_get<Cmp::Npc::MoveCompass>( npc_entity );
  const auto query_compass = compass_cmp ? compass_cmp->get_compass() : PathFinding::QueryCompass::CARDINAL;

  // Snap goal to cell top-left: player moves sub-grid so can appear up to 31px into an
  // adjacent cell, exceeding the 24px too_far threshold when NPC approaches from left/above.
  Cmp::Position grid_target( Utils::snap_to_grid( target_pos.position, Utils::Rounding::TOWARDS_ZERO ), target_pos.size );

  // Pathfind the footprint's anchor cell. A multiblock NPC is top-left anchored but stands on the cells given by
  // its sprite's collision mask, and needs clearance for all of them.
  auto *footprint_cmp = reg.try_get<Cmp::Npc::Footprint>( npc_entity );
  if ( not footprint_cmp ) return PathfindResult::Blocked;
  const Cmp::Npc::Footprint &footprint = *footprint_cmp;
  const Cmp::Position start_pos = footprint.anchor( npc_pos_cmp->position );

  // Every light is a wall, except the one(s) illuminating the target: those stay passable so the
  // boundary stop below can halt the NPC at their edge. Test the target's real (unsnapped) position so
  // this agrees with `target_illuminated`. A* never tests the start cell, so an NPC caught inside a
  // light can still step out to an unlit neighbour, but it can't walk deeper through it.
  auto is_lit = [&]( const Cmp::Position &pos )
  { return lights->blocks( pos, target_illuminated ? std::span( &target_pos, 1 ) : std::span<const Cmp::Position>() ); };
  // an NPC that grass blocks ("grass_slowdown" 1.0 in npc.json) never steps into grass it isn't already in
  const auto *grass_slowdown_cmp = reg.try_get<Cmp::Npc::GrassSlowdown>( npc_entity );
  const bool grass_blocks = grass_slowdown_cmp and grass_slowdown_cmp->is_blocked();
  auto steps_into_grass = [&]( const Cmp::Position &pos ) { return Utils::enters_grass( reg, *npc_pos_cmp, pos ); };

  // an NPC that avoids the spawn area ("avoids_spawn" in npc.json) never paths through it, so it waits at its edge
  const bool avoids_spawn = reg.all_of<Cmp::Npc::AvoidsSpawn>( npc_entity );

  std::function<bool( const Cmp::Position & )> is_blocked;
  if ( lights or grass_blocks or avoids_spawn )
  {
    is_blocked = [&]( const Cmp::Position &pos )
    {
      return ( lights and is_lit( pos ) ) or ( grass_blocks and steps_into_grass( pos ) ) or
             ( avoids_spawn and Utils::Player::is_in_spawn( reg, pos ) );
    };
  }
  const std::vector<PathFinding::PathNode> path = PathFinding::astar( reg, navmesh, start_pos, grid_target, query_compass, is_blocked,
                                                                      footprint.cells(), closest_if_unreachable );

  SPDLOG_DEBUG( "{} pathsize: {}", static_cast<uint32_t>( npc_entity ), path.size() );
  if ( path.size() <= 1 ) return PathfindResult::NoPath;

  Cmp::Position next_npc_pos = path[1].pos;

  // the path is in terms of the footprint's anchor cell; the NPC's position is top-left anchored
  const sf::Vector2f next_position = footprint.top_left_for_anchor( next_npc_pos.position );

  // The boundary stops below apply to every cell the NPC would stand on at its next step
  auto any_next_cell = [&]( auto &&test ) { return std::ranges::any_of( footprint.world_cells( next_position ), test ); };

  // If player is in spawn, only stop when the very next step would cross into spawn.
  // This lets the NPC walk the full path to the boundary before stopping.
  if ( target_in_spawn and any_next_cell( [&]( const Cmp::Position &cell ) { return Utils::Player::is_in_spawn( reg, cell ); } ) )
  {
    reg.emplace_or_replace<Cmp::Direction>( npc_entity, Cmp::Direction( { 0.0f, 0.0f } ) );
    return PathfindResult::Blocked;
  }

  // If the player is illuminated, only stop when the very next step would cross into the radius of
  // whichever light source is currently illuminating them. This lets the NPC walk the full path to
  // that light's boundary before stopping, mirroring the spawn-boundary check above.
  const bool next_step_lit = any_next_cell( [&]( const Cmp::Position &cell )
  { return lights ? lights->illuminates( cell ) : Utils::Collision::is_position_illuminated( reg, cell ); } );
  if ( target_illuminated and next_step_lit )
  {
    reg.emplace_or_replace<Cmp::Direction>( npc_entity, Cmp::Direction( { 0.0f, 0.0f } ) );
    return PathfindResult::Blocked;
  }

  // calculate the direction and update the NPC lerp
  auto candidate_lerp_pos = Cmp::LerpPosition( next_position, npc_lerp_speed_cmp->speed );
  auto distance_to_target = next_position - npc_pos_cmp->position;
  if ( distance_to_target == sf::Vector2f( 0.0f, 0.0f ) ) return PathfindResult::Blocked;

  // a closed university room door on the way (the Watchman navmesh routes through them): stop, facing it, so
  // Sys::UniversityRoomDoorSystem sees the NPC knocking on it
  if ( any_next_cell( [&]( const Cmp::Position &cell ) { return Utils::University::closed_room_door_at( reg, cell.position ) != entt::null; } ) )
  {
    reg.emplace_or_replace<Cmp::Direction>( npc_entity, Cmp::Direction( distance_to_target.normalized() ) );
    return PathfindResult::Blocked;
  }

  // prevent NPC warping via another NPCs pathfinding
  const bool too_far = std::abs( distance_to_target.x ) >= Constants::kGridSizePxF.x * 1.5f or
                       std::abs( distance_to_target.y ) >= Constants::kGridSizePxF.y * 1.5f;
  if ( too_far ) return PathfindResult::Blocked;

  // NPCs wait until their next cells are free of other NPCs, otherwise they stack into one visual blob
  if ( next_cells_occupied( reg, npc_entity, footprint, next_position ) ) return PathfindResult::Blocked;

  auto norm_direction = Cmp::Direction( distance_to_target.normalized() );

  reg.emplace_or_replace<Cmp::Direction>( npc_entity, norm_direction );
  reg.emplace_or_replace<Cmp::LerpPosition>( npc_entity, candidate_lerp_pos );
  return PathfindResult::Moved;
}

} // namespace Game::Utils::Npc