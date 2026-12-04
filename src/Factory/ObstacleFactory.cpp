#include <Components/AbsoluteAlpha.hpp>
#include <Components/AnimData.hpp>
#include <Components/Armable.hpp>
#include <Components/WorldTile.hpp>
#include <Components/DestroyedObstacle.hpp>
#include <Components/Npc/NoPathFinding.hpp>
#include <Components/Obstacle.hpp>
#include <Components/ObstacleCap.hpp>
#include <Components/Particle/BlockParticle.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Player/NoPath.hpp>
#include <Components/UUID.hpp>
#include <Components/Wall.hpp>
#include <Components/ZOrderValue.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Utils/Constants.hpp>
#include <entt/entity/fwd.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace Game::Factory::Obstacle
{

entt::entity create_world_pos( entt::registry &registry, const sf::Vector2f &pos )
{
  auto entity = registry.create();
  registry.emplace_or_replace<Cmp::Position>( entity, pos, Constants::kGridSizePxF );
  registry.emplace_or_replace<Cmp::WorldTile>( entity );
  // floor tiles are bomb targets too
  registry.emplace_or_replace<Cmp::Armable>( entity );
  return entity;
}

bool add_obstacle( entt::registry &reg, entt::entity entity, const PathFinding::SpatialHashGrid *reserved_sm )
{
  auto *pos_cmp = reg.try_get<Cmp::Position>( entity );
  if ( not pos_cmp ) return false;

  if ( ( reserved_sm != nullptr ) && not reserved_sm->at( *pos_cmp ).empty() ) return false;

  if ( reg.all_of<Cmp::DestroyedObstacle>( entity ) ) { reg.remove<Cmp::DestroyedObstacle>( entity ); }
  reg.emplace_or_replace<Cmp::Obstacle>( entity );
  reg.emplace_or_replace<Cmp::Npc::NoPathFinding>( entity );
  reg.emplace_or_replace<Cmp::Particle::BlockParticle>( entity );
  return true;
}

void add_obstacle_cap( entt::registry &reg, entt::entity entity ) { reg.emplace_or_replace<Cmp::ObstacleCap>( entity ); }

float cap_zorder_over_walls( const entt::registry &reg, const PathFinding::SpatialHashGrid *reserved_sm, const Cmp::Position &main_pos,
                             const Cmp::Position &cap_pos, float default_zorder )
{
  // Wall sprites sort from just above their bottom edge (main_pos.y - 0.01 here), so stay below anything sorting at main_pos.y
  constexpr float kCapOverWallEpsilon = 0.005f;
  if ( reserved_sm == nullptr ) return default_zorder;

  auto is_wall = [&]( entt::entity e ) { return reg.valid( e ) and reg.all_of<Cmp::Wall, Cmp::ZOrderValue>( e ); };

  // main block hidden under a wall sprite: keep its cap hidden too
  if ( std::ranges::any_of( reserved_sm->at( main_pos ), is_wall ) ) return default_zorder;

  float zorder = default_zorder;
  for ( auto e : reserved_sm->at( cap_pos ) )
  {
    if ( not is_wall( e ) ) continue;
    zorder = std::max( zorder, reg.get<Cmp::ZOrderValue>( e ).get() + kCapOverWallEpsilon );
  }
  return zorder;
}

std::pair<entt::entity, entt::entity> add_building_wall( entt::registry &reg, PathFinding::SpatialHashGrid *reserved_sm, entt::entity main_entt,
                                                         const Sprites::SpriteSheet &ss_main, const Sprites::SpriteSheet &ss_cap )
{
  // blocking wall, same scheme as CryptSystem::decorate_interior_wall()
  const Cmp::Position main_pos_cmp = reg.get<Cmp::Position>( main_entt );
  const auto uuid = Cmp::UUID::generate();
  add_obstacle( reg, main_entt );
  decorate_obstacle( reg, main_entt, main_pos_cmp, ss_main, 0, ss_main.zorder( 0, main_pos_cmp.y() ) );
  reg.emplace_or_replace<Cmp::UUID>( main_entt, uuid );
  if ( reserved_sm ) reserved_sm->insert( main_entt, main_pos_cmp );

  // every wall cell gets a cap in the cell above, drawn over any wall there
  const auto cap_entt = reg.create();
  const Cmp::Position cap_pos_cmp( { main_pos_cmp.x(), main_pos_cmp.y() - main_pos_cmp.size.y }, main_pos_cmp.size );
  reg.emplace_or_replace<Cmp::Position>( cap_entt, cap_pos_cmp );
  const float cap_zorder = cap_zorder_over_walls( reg, reserved_sm, main_pos_cmp, cap_pos_cmp, ss_cap.zorder( 0, main_pos_cmp.y() ) );
  decorate_obstacle( reg, cap_entt, cap_pos_cmp, ss_cap, 0, cap_zorder, false );
  reg.emplace_or_replace<Cmp::UUID>( cap_entt, uuid );
  add_obstacle_cap( reg, cap_entt );
  if ( reserved_sm ) reserved_sm->insert( cap_entt, cap_pos_cmp );
  return { main_entt, cap_entt };
}

void decorate_obstacle( entt::registry &reg, entt::entity entity, Cmp::Position pos_cmp, const Sprites::SpriteSheet &ms, std::size_t sprite_tile_idx,
                        float zorder, bool blocking, const PathFinding::SpatialHashGrid *reserved_sm )
{
  if ( sprite_tile_idx > ms.sheet_size() - 1 )
  {
    throw std::runtime_error( "Unable to get index " + std::to_string( sprite_tile_idx ) + " in " + ms.type().str() +
                              " ( size: " + std::to_string( ms.sheet_size() ) + " )" );
  }
  // Use the non-zero function arg, otherwise the json zorder resolved against the sprite y-axis
  Cmp::ZOrderValue zorder_cmp( zorder != 0 ? zorder : ms.zorder( sprite_tile_idx, pos_cmp.position.y ) );

  if ( reg.any_of<Cmp::Player::Character>( entity ) ) { return; }
  if ( ( reserved_sm != nullptr ) && not reserved_sm->at( pos_cmp ).empty() ) { return; }
  if ( reg.all_of<Cmp::DestroyedObstacle>( entity ) ) { reg.remove<Cmp::DestroyedObstacle>( entity ); }
  reg.emplace_or_replace<Cmp::ZOrderValue>( entity, zorder_cmp );

  if ( blocking )
  {
    reg.emplace_or_replace<Cmp::Player::NoPath>( entity );
    reg.emplace_or_replace<Cmp::Particle::BlockParticle>( entity );
  }
  reg.emplace_or_replace<Cmp::AbsoluteAlpha>( entity, 255 );
  reg.emplace_or_replace<Cmp::Armable>( entity );
  // clang-format off
  reg.emplace_or_replace<Cmp::AnimData>( entity, Cmp::AnimData::Config{ 
        .sprite_type = ms.type(), 
        .frame_index_offset = sprite_tile_idx,
        .enabled = true
  });
  // clang-format on
  reg.emplace_or_replace<Cmp::Armable>( entity );

  SPDLOG_DEBUG( "Added obstacle {} at [{},{}] Z: {}", ms.get_display_name(), pos_cmp.x(), pos_cmp.y(), zorder_cmp.get() );
}

void remove_obstacle( entt::registry &reg, entt::entity search_entt, DeleteExtras delete_extras,
                      const PathFinding::SpatialHashGridSharedPtr &reserved_sm )
{
  if ( not reg.valid( search_entt ) ) return;

  Cmp::UUID search_uuid_cmp;
  auto *search_uuid_cmp_ptr = reg.try_get<Cmp::UUID>( search_entt );
  if ( search_uuid_cmp_ptr ) { search_uuid_cmp = *search_uuid_cmp_ptr; }

  if ( reserved_sm )
  {
    if ( auto *search_pos_cmp = reg.try_get<Cmp::Position>( search_entt ) ) reserved_sm->remove( search_entt, *search_pos_cmp );
  }

  reg.remove<Cmp::Obstacle>( search_entt );
  reg.remove<Cmp::ZOrderValue>( search_entt );
  reg.remove<Cmp::Npc::NoPathFinding>( search_entt );
  reg.remove<Cmp::Player::NoPath>( search_entt );
  reg.remove<Cmp::Particle::BlockParticle>( search_entt );
  reg.remove<Cmp::AbsoluteAlpha>( search_entt );
  reg.remove<Cmp::AnimData>( search_entt );
  reg.remove<Cmp::UUID>( search_entt );
  SPDLOG_DEBUG( "Removing obstacle {} - {}", static_cast<uint32_t>( search_entt ), search_uuid_cmp.str() );

  // don't search for all zeroes UUID
  if ( search_uuid_cmp.empty() )
  {
    SPDLOG_DEBUG( "This obstacle {} does not have a matching cap obstacle {}", static_cast<uint32_t>( search_entt ), search_uuid_cmp.str() );
    return;
  }

  // delete any cap entity (tied to obstacle entt by UUID)
  for ( auto [cap_entt, cap_uuid_cmp] : reg.view<Cmp::UUID>().each() )
  {
    if ( cap_uuid_cmp != search_uuid_cmp ) continue;
    SPDLOG_DEBUG( "Removing matching obstacle {} - {}", static_cast<uint32_t>( cap_entt ), search_uuid_cmp.str() );
    if ( delete_extras == DeleteExtras::Yes )
    {
      // capture position before destroy - registry::destroy can invalidate component references via swap-and-pop
      if ( reserved_sm )
      {
        if ( auto *cap_pos_cmp = reg.try_get<Cmp::Position>( cap_entt ) ) reserved_sm->remove( cap_entt, *cap_pos_cmp );
      }
      reg.destroy( cap_entt );
    }
  }
}

void remove_obstacle( entt::registry &reg, entt::entity search_entt, DeleteExtras delete_extras, const UUIDEntityMap &uuid_map,
                      const PathFinding::SpatialHashGridSharedPtr &reserved_sm )
{
  if ( not reg.valid( search_entt ) ) return;

  Cmp::UUID search_uuid_cmp;
  auto *search_uuid_cmp_ptr = reg.try_get<Cmp::UUID>( search_entt );
  if ( search_uuid_cmp_ptr ) { search_uuid_cmp = *search_uuid_cmp_ptr; }

  if ( reserved_sm )
  {
    if ( auto *search_pos_cmp = reg.try_get<Cmp::Position>( search_entt ) ) reserved_sm->remove( search_entt, *search_pos_cmp );
  }

  reg.remove<Cmp::Obstacle>( search_entt );
  reg.remove<Cmp::ZOrderValue>( search_entt );
  reg.remove<Cmp::Npc::NoPathFinding>( search_entt );
  reg.remove<Cmp::Player::NoPath>( search_entt );
  reg.remove<Cmp::Particle::BlockParticle>( search_entt );
  reg.remove<Cmp::AbsoluteAlpha>( search_entt );
  reg.remove<Cmp::AnimData>( search_entt );
  reg.remove<Cmp::UUID>( search_entt );
  SPDLOG_DEBUG( "Removing obstacle {} - {}", static_cast<uint32_t>( search_entt ), search_uuid_cmp.str() );

  if ( delete_extras == DeleteExtras::No || search_uuid_cmp.empty() ) return;

  // O(1) cap entity lookup — map contains only cap entities (UUID present, no Obstacle)
  auto it = uuid_map.find( search_uuid_cmp );
  if ( it != uuid_map.end() && reg.valid( it->second ) )
  {
    SPDLOG_DEBUG( "Removing matching cap entity {} - {}", static_cast<uint32_t>( it->second ), search_uuid_cmp.str() );
    if ( reserved_sm )
    {
      if ( auto *cap_pos_cmp = reg.try_get<Cmp::Position>( it->second ) ) reserved_sm->remove( it->second, *cap_pos_cmp );
    }
    reg.destroy( it->second );
    return;
  }

  // Fallback: cap was created after the map was built (e.g. mid-shuffle decorate_interior_wall)
  for ( auto [cap_entt, cap_uuid_cmp] : reg.view<Cmp::UUID>().each() )
  {
    if ( cap_uuid_cmp != search_uuid_cmp ) continue;
    SPDLOG_DEBUG( "Removing cap entity (fallback scan) {} - {}", static_cast<uint32_t>( cap_entt ), search_uuid_cmp.str() );
    if ( reserved_sm )
    {
      if ( auto *cap_pos_cmp = reg.try_get<Cmp::Position>( cap_entt ) ) reserved_sm->remove( cap_entt, *cap_pos_cmp );
    }
    reg.destroy( cap_entt );
    break;
  }
}

} // namespace Game::Factory::Obstacle
