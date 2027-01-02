#include <Components/AbsoluteAlpha.hpp>
#include <Components/AbsoluteRenderOffset.hpp>
#include <Components/AnimData.hpp>
#include <Components/Armable.hpp>
#include <Components/WorldTile.hpp>
#include <Components/DestroyedObstacle.hpp>
#include <Components/FractalCurve.hpp>
#include <Components/Npc/NoPathFinding.hpp>
#include <Components/Obstacle.hpp>
#include <Components/ObstacleCap.hpp>
#include <Components/Particle/BlockParticle.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Player/NoPath.hpp>
#include <Components/Random.hpp>
#include <Components/UUID.hpp>
#include <Components/Wall.hpp>
#include <Components/ZOrderValue.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <Factory/ParticleFactory.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Fractal.hpp>
#include <Utils/Maths.hpp>
#include <entt/entity/fwd.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <numbers>
#include <ranges>
#include <stdexcept>
#include <utility>
#include <vector>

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

entt::entity add_cap( entt::registry &reg, entt::entity main_entt, const Sprites::SpriteSheet &ss_cap, std::size_t sprite_tile_idx, float zorder,
                      PathFinding::SpatialHashGrid *grid )
{
  const Cmp::Position main_pos_cmp = reg.get<Cmp::Position>( main_entt );
  const auto cap_entt = reg.create();
  reg.emplace_or_replace<Cmp::Position>( cap_entt, main_pos_cmp );
  decorate_obstacle( reg, cap_entt, main_pos_cmp, ss_cap, sprite_tile_idx, zorder, false );
  reg.emplace_or_replace<Cmp::AbsoluteRenderOffset>( cap_entt, Cmp::ObstacleCap::kRenderOffset );
  reg.emplace_or_replace<Cmp::UUID>( cap_entt, reg.get<Cmp::UUID>( main_entt ) );
  reg.emplace_or_replace<Cmp::ObstacleCap>( cap_entt );
  if ( grid ) grid->insert( cap_entt, main_pos_cmp );
  return cap_entt;
}

float cap_zorder_over_walls( const entt::registry &reg, const PathFinding::SpatialHashGrid *reserved_sm, const Cmp::Position &main_pos,
                             float default_zorder )
{
  // Wall sprites sort from just above their bottom edge (main_pos.y - 0.01 here), so stay below anything sorting at main_pos.y
  constexpr float kCapOverWallEpsilon = 0.005f;
  if ( reserved_sm == nullptr ) return default_zorder;

  auto is_wall = [&]( entt::entity e ) { return reg.valid( e ) and reg.all_of<Cmp::Wall, Cmp::ZOrderValue>( e ); };

  // main block hidden under a wall sprite: keep its cap hidden too
  if ( std::ranges::any_of( reserved_sm->at( main_pos ), is_wall ) ) return default_zorder;

  float zorder = default_zorder;
  const Cmp::Position drawn_pos( main_pos.position + Cmp::ObstacleCap::kRenderOffset, main_pos.size );
  for ( auto e : reserved_sm->at( drawn_pos ) )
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
  add_obstacle( reg, main_entt );
  decorate_obstacle( reg, main_entt, main_pos_cmp, ss_main, 0, ss_main.zorder( 0, main_pos_cmp.y() ) );
  reg.emplace_or_replace<Cmp::UUID>( main_entt, Cmp::UUID::generate() );
  if ( reserved_sm ) reserved_sm->insert( main_entt, main_pos_cmp );

  // every wall gets a cap, drawn over any wall in the cell above
  const float cap_zorder = cap_zorder_over_walls( reg, reserved_sm, main_pos_cmp, ss_cap.zorder( 0, main_pos_cmp.y() ) );
  const auto cap_entt = add_cap( reg, main_entt, ss_cap, 0, cap_zorder, reserved_sm );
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

void add_dig_hit_effects( entt::registry &reg, const Cmp::Position &obstacle_pos, const Cmp::UUID &uuid )
{
  constexpr int kCracksPerHit = 3;

  // the cracks are drawn in the z-order queue just above the obstacle and its cap (which share its UUID), so later
  // layers such as the graveyard mist cover them
  constexpr float kCrackOverObstacleEpsilon = 0.005f;
  float crack_zorder = obstacle_pos.y();
  for ( auto [ob_entt, ob_uuid_cmp, ob_zorder_cmp] : reg.view<Cmp::UUID, Cmp::ZOrderValue>( entt::exclude<Cmp::ObstacleCrack> ).each() )
  {
    if ( ob_uuid_cmp == uuid ) crack_zorder = std::max( crack_zorder, ob_zorder_cmp.get() + kCrackOverObstacleEpsilon );
  }

  for ( auto crack_iter : std::views::iota( 0, kCracksPerHit ) )
  {
    auto dig_particle_uuid = Cmp::UUID::generate();
    Particle::add_obstacledig_ps( reg, "graveyard.obstacle.particle.dig", 5, 2.f, 50.f, 7.f, dig_particle_uuid, obstacle_pos.position, obstacle_pos.y() );

    sf::Vector2f crack_start_pos( obstacle_pos.getCenter().x, obstacle_pos.getCenter().y - 12.f ); // offset for obstacle cap
    constexpr float kCrackLengthRatio = 0.4f;
    float crack_length = Constants::kGridSizePxF.x * kCrackLengthRatio;

    // Cracks land on one of the fixed kCrackAngleStepDeg-spaced slots around the circle (picked
    // at random, not in sequence), and never within kCrackAngleStepDeg of a crack already on
    // this obstacle (checked directly via circular distance, not slot indices, since the slot
    // grid itself is rotated per crack_iter below). The grid's own rotation is derived from the
    // obstacle's UUID so it's stable across hits but differs per obstacle instance, with each of
    // the kCracksPerHit cracks generated for this hit additionally offset from one another so
    // they don't all draw from the same rotated grid.
    constexpr float kCrackAngleStepDeg = 70.f;
    constexpr int kCrackSlotCount = static_cast<int>( 360.f / kCrackAngleStepDeg );
    float base_angle_deg = static_cast<float>( std::hash<Cmp::UUID>{}( uuid ) % 360 ) +
                           ( static_cast<float>( crack_iter ) * ( 360.f / static_cast<float>( kCracksPerHit ) ) );

    std::vector<float> used_angles_deg;
    for ( auto [ob_crack_entt, ob_crack_cmp, ob_crack_uuid] : reg.view<Cmp::ObstacleCrack, Cmp::UUID>().each() )
    {
      if ( ob_crack_uuid != uuid ) continue;
      if ( ob_crack_cmp.sequence.size() < 2 or ob_crack_cmp.sequence.front().empty() or ob_crack_cmp.sequence.back().empty() ) continue;

      sf::Vector2f existing_dir = ob_crack_cmp.sequence.back().front().position - ob_crack_cmp.sequence.front().front().position;
      float existing_angle_deg = std::atan2( existing_dir.y, existing_dir.x ) * 180.f / std::numbers::pi_v<float>;
      if ( existing_angle_deg < 0.f ) existing_angle_deg += 360.f;
      used_angles_deg.push_back( existing_angle_deg );
    }

    std::vector<int> free_slots;
    for ( int slot = 0; slot < kCrackSlotCount; ++slot )
    {
      float candidate_deg = std::fmod( base_angle_deg + ( static_cast<float>( slot ) * kCrackAngleStepDeg ), 360.f );
      bool too_close = std::ranges::any_of( used_angles_deg, [&]( float used_deg )
      { return Utils::Maths::circular_angle_diff_deg( candidate_deg, used_deg ) < kCrackAngleStepDeg; } );
      if ( not too_close ) free_slots.push_back( slot );
    }
    // every slot on this obstacle is already taken - fall back to a plain random pick
    int crack_slot = free_slots.empty() ? Cmp::RandomInt( 0, kCrackSlotCount - 1 ).gen()
                                        : free_slots[Cmp::RandomInt( 0, static_cast<int>( free_slots.size() ) - 1 ).gen()];

    float crack_angle_deg = std::fmod( base_angle_deg + ( static_cast<float>( crack_slot ) * kCrackAngleStepDeg ), 360.f );
    float crack_angle = crack_angle_deg * std::numbers::pi_v<float> / 180.f;
    sf::Vector2f crack_end_pos = crack_start_pos + sf::Vector2f{ std::cos( crack_angle ), std::sin( crack_angle ) } * crack_length;
    Cmp::ObstacleCrack::AngleDeviations crack_angles{ .inner = 1.f, .outer = 1.f };
    Cmp::ObstacleCrack obstacle_crack_cmp( crack_start_pos, crack_end_pos, crack_angles, sf::Time::Zero );
    for ( auto _ : std::views::iota( 0, 3 ) )
    {
      Utils::Fractal::subdivide( obstacle_crack_cmp.sequence, obstacle_crack_cmp.m_deviations, 1 );
    }
    auto entt_main = reg.create();
    reg.emplace_or_replace<Cmp::ObstacleCrack>( entt_main, obstacle_crack_cmp );
    reg.emplace_or_replace<Cmp::UUID>( entt_main, uuid );
    reg.emplace_or_replace<Cmp::ZOrderValue>( entt_main, crack_zorder );
  }
}

void add_dig_break_effects( entt::registry &reg, const Cmp::Position &obstacle_pos )
{
  auto dig_particle_uuid = Cmp::UUID::generate();
  Particle::add_obstacledig_ps( reg, "graveyard.obstacle.particle.dig", 50, 2.f, 50.f, 14.f, dig_particle_uuid, obstacle_pos.position, obstacle_pos.y() );
}

void remove_dig_cracks( entt::registry &reg, const Cmp::UUID &uuid )
{
  // copied out first: destroying a crack changes the view being walked
  std::vector<entt::entity> cracks;
  for ( auto [ob_crack_entt, ob_crack_cmp, ob_crack_uuid] : reg.view<Cmp::ObstacleCrack, Cmp::UUID>().each() )
  {
    if ( ob_crack_uuid == uuid ) cracks.push_back( ob_crack_entt );
  }
  reg.destroy( cracks.begin(), cracks.end() );
}

} // namespace Game::Factory::Obstacle
