
#include <Audio/SoundBank.hpp>
#include <Components/Altar/Segment.hpp>
#include <Components/AnimData.hpp>
#include <Components/Crypt/BuildingSegment.hpp>
#include <Components/Direction.hpp>
#include <Components/Exit.hpp>
#include <Components/Grave/Segment.hpp>
#include <Components/Hazard/FieldCell.hpp>
#include <Components/Inventory/WorldItem.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Obstacle.hpp>
#include <Components/Particle/SpriteOwner.hpp>
#include <Components/PendingTeleport.hpp>
#include <Components/Persistent/GravityWellDiameter.hpp>
#include <Components/Persistent/GravityWellForce.hpp>
#include <Components/Persistent/WormHoleWaitForPlayer.hpp>
#include <Components/Persistent/WormholeAbortThreshold.hpp>
#include <Components/Persistent/WormholeSeed.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Player/Flying.hpp>
#include <Components/Player/Mortality.hpp>
#include <Components/RectBounds.hpp>
#include <Components/UUID.hpp>
#include <Components/Wall.hpp>
#include <Components/Wormhole/MultiBlock.hpp>
#include <Components/Wormhole/Singularity.hpp>
#include <Components/ZOrderValue.hpp>
#include <Events/PlayerPullEvent.hpp>
#include <Events/TeleportEntityEvent.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <Factory/ParticleFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderSystem.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Systems/Threats/WormholeSystem.hpp>
#include <Utils/Collision.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Player.hpp>
#include <Utils/Random.hpp>
#include <Utils/Utils.hpp>

#include <SFML/System/Vector2.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace Game::Sys
{

WormholeSystem::WormholeSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseSystem( reg, window, sound_bank )
{
  SPDLOG_DEBUG( "WormholeSystem initialized" );
}

void WormholeSystem::check_player_wormhole_collision()
{
  auto wormhole_view = reg().view<Cmp::Wormhole::Singularity, Cmp::Position>();
  auto all_actors_view = reg().view<Cmp::Direction, Cmp::Position>();

  // a flying player over the singularity aborts the whole sequence before the point of no return
  if ( abort_jump_if_flying_over() ) return;

  // a wormhole waiting for the player only starts its jump sequence (and sfx) once the player is a candidate
  const bool wait_for_player = Sys::PersistSystem::get<Cmp::Persist::WormHoleWaitForPlayer>( reg() ).get_value();
  const entt::entity player_entity = Utils::Player::get_entity( reg() );
  const auto player_is_jump_candidate = [&]()
  {
    const auto *player_jump_cmp = reg().try_get<Cmp::PendingTeleport>( player_entity );
    return player_jump_cmp and not player_jump_cmp->event;
  };

  // First, check for any jump candidates that are NOT colliding. TeleportSystem ticks the PendingTeleport timers;
  // candidates with an event are other (non-wormhole) teleports in flight, so leave them alone
  auto jump_view = reg().view<Cmp::PendingTeleport>();
  for ( auto [entity, jump_cmp] : jump_view.each() )
  {
    if ( jump_cmp.event ) continue;
    bool still_colliding = false;

    auto *jump_pos_cmp = reg().try_get<Cmp::Position>( entity );
    if ( not jump_pos_cmp )
    {
      SPDLOG_DEBUG( "Entity {} has PendingTeleport but NO Position component - removing jump", static_cast<uint32_t>( entity ) );
      reg().remove<Cmp::PendingTeleport>( entity );
      continue;
    }

    for ( auto [wormhole_entity, wormhole_cmp, wh_pos_cmp] : wormhole_view.each() )
    {
      auto wh_hitbox_redux = Cmp::RectBounds::scaled( wh_pos_cmp.position, wh_pos_cmp.size, 1.f );
      if ( ( jump_pos_cmp != nullptr ) && jump_pos_cmp->findIntersection( wh_hitbox_redux.getBounds() ) )
      {
        still_colliding = true;
        break;
      }
    }

    if ( not still_colliding )
    {
      SPDLOG_WARN( "Entity {} has PendingTeleport but is NO LONGER colliding - removing jump component", static_cast<uint32_t>( entity ) );
      reg().remove<Cmp::PendingTeleport>( entity );
      // while waiting, only the player leaving stops the sequence; the sfx isn't playing until they join
      if ( not wait_for_player or entity == player_entity ) m_sound_bank.get_effect( "wormhole_jump" ).stop();
    }
  }

  // Now check for new/ongoing collisions and collect entities ready to teleport
  for ( auto [actor_entity, actor_dir_cmp, actor_pos_cmp] : all_actors_view.each() )
  {
    // a flying player past the point of no return is unaffected - they hover over the wormhole
    if ( reg().all_of<Cmp::Player::Flying>( actor_entity ) ) continue;

    for ( auto [wormhole_entity, wormhole_cmp, wh_pos_cmp] : wormhole_view.each() )
    {

      auto wh_hitbox_redux = Cmp::RectBounds::scaled( wh_pos_cmp.position, wh_pos_cmp.size, 1.f );
      if ( !actor_pos_cmp.findIntersection( wh_hitbox_redux.getBounds() ) ) continue;

      // Check if jump component already exists
      auto *wh_jump_cmp = reg().try_get<Cmp::PendingTeleport>( actor_entity );
      if ( not wh_jump_cmp )
      {
        // First collision - create component
        reg().emplace<Cmp::PendingTeleport>( actor_entity );
        SPDLOG_INFO( "Entity {} is jump candidate.", static_cast<uint32_t>( actor_entity ) );
        // restart the jump sfx for each actor processed so that it is heard by the last actor.
        // There is adequate lead time on the sfx (~2secs) to prevent restart stuttering.
        // A waiting wormhole stays quiet until the player joins: NPCs dragged in before then aren't jumping yet.
        if ( not wait_for_player or actor_entity == player_entity or player_is_jump_candidate() )
        {
          m_sound_bank.get_effect( "wormhole_jump" ).play();
        }
      }
    }
  }

  // Count how many wormhole jump candidates there are, and how many are ready to teleport
  std::size_t jump_candidate_count = 0;
  std::size_t teleport_ready_count = 0;
  bool player_is_candidate = false;
  for ( auto [entity, jump_cmp] : jump_view.each() )
  {
    if ( jump_cmp.event ) continue;
    jump_candidate_count++;
    if ( entity == player_entity ) player_is_candidate = true;
    // Check if cooldown complete
    if ( jump_cmp.elapsed >= jump_cmp.duration ) { teleport_ready_count++; }
  }

  // the wormhole can be told to hold its NPCs until the player joins them
  if ( wait_for_player and not player_is_candidate )
  {
    // stop the waiting NPCs half way through their fade so they don't sit invisible in the singularity
    for ( auto [entity, jump_cmp] : jump_view.each() )
    {
      if ( jump_cmp.event ) continue;
      jump_cmp.elapsed = std::min( jump_cmp.elapsed, jump_cmp.duration * kWaitingNpcFadeCap );
    }
    return;
  }

  // Commence teleportation if all entities are ready to jump
  if ( teleport_ready_count == jump_candidate_count and teleport_ready_count > 0 )
  {
    SPDLOG_INFO( "Teleportation commencing. Jump candidates: {}", jump_candidate_count );
    std::vector<entt::entity> jump_list;
    for ( auto [entity, jump_cmp] : jump_view.each() )
    {
      if ( not jump_cmp.event ) jump_list.push_back( entity );
    }
    for ( auto entity : jump_list )
    {

      // Get random teleported position for this actor entity
      auto [new_spawn_entity, new_spawn_pos_cmp] = find_spawn_location( 0 );
      if ( new_spawn_entity == entt::null )
      {
        SPDLOG_ERROR( "Teleport failed: no valid destination found for entity {}", static_cast<uint32_t>( entity ) );
        continue;
      }

      Factory::Obstacle::remove_obstacle( reg(), new_spawn_entity, Factory::Obstacle::DeleteExtras::Yes, m_reserved_sm.lock() );
      for_each_npc_navmesh( [&]( PathFinding::SpatialHashGrid &navmesh ) { navmesh.insert( new_spawn_entity, new_spawn_pos_cmp ); } );
      // clang-format off
      reg().emplace_or_replace<Cmp::AnimData>( new_spawn_entity, Cmp::AnimData::Config{ .sprite_type = "sprite.graveyard.detonated", .enabled = true });
      // clang-format on
      reg().emplace_or_replace<Cmp::ZOrderValue>( new_spawn_entity, new_spawn_pos_cmp.position.y - 256.f );

      // TeleportSystem keeps the navmeshes in sync with the move
      SPDLOG_DEBUG( "Entity {} - TELEPORTING NOW!", static_cast<uint32_t>( entity ) );
      reg().remove<Cmp::PendingTeleport>( entity );
      get_systems_event_queue().trigger( Events::TeleportEntityEvent( entity, new_spawn_pos_cmp.position ) );
    }

    // respawn the wormhole now all entities have teleported
    SPDLOG_INFO( "Teleportation complete. Jump candidates: {}", jump_list.size() );
    despawn_wormhole();
    spawn_wormhole( WormholeSystem::SpawnPhase::Respawn );
  }
}

sf::Time WormholeSystem::jump_sequence_elapsed( entt::registry &reg )
{
  // waiting NPCs may have been in the singularity long before the player: time the sequence from the player's arrival
  if ( Sys::PersistSystem::get<Cmp::Persist::WormHoleWaitForPlayer>( reg ).get_value() )
  {
    const auto *player_jump_cmp = reg.try_get<Cmp::PendingTeleport>( Utils::Player::get_entity( reg ) );
    if ( not player_jump_cmp or player_jump_cmp->event ) return sf::Time::Zero;
    return player_jump_cmp->elapsed;
  }

  sf::Time elapsed = sf::Time::Zero;
  for ( auto [entity, jump_cmp] : reg.view<Cmp::PendingTeleport>().each() )
  {
    if ( jump_cmp.event ) continue;
    elapsed = std::max( elapsed, jump_cmp.elapsed );
  }
  return elapsed;
}

bool WormholeSystem::is_player_committed_to_jump( entt::registry &reg )
{
  const auto *player_jump_cmp = reg.try_get<Cmp::PendingTeleport>( Utils::Player::get_entity( reg ) );
  if ( not player_jump_cmp or player_jump_cmp->event ) return false;
  const float threshold = Sys::PersistSystem::get<Cmp::Persist::WormholeAbortThreshold>( reg ).get_value();
  return jump_sequence_elapsed( reg ).asSeconds() >= threshold;
}

bool WormholeSystem::abort_jump_if_flying_over()
{
  if ( not Utils::Player::is_flying( reg() ) ) return false;

  const auto &player_pos = Utils::Player::get_position( reg() );
  bool over_singularity = false;
  for ( auto [wormhole_entity, wormhole_cmp, wh_pos_cmp] : reg().view<Cmp::Wormhole::Singularity, Cmp::Position>().each() )
  {
    if ( player_pos.findIntersection( wh_pos_cmp ) ) over_singularity = true;
  }
  if ( not over_singularity ) return false;

  // past the point of no return the sequence carries on without the player
  const float threshold = Sys::PersistSystem::get<Cmp::Persist::WormholeAbortThreshold>( reg() ).get_value();
  if ( jump_sequence_elapsed( reg() ).asSeconds() >= threshold ) return false;

  // a wormhole waiting for the player only loses the player: its NPCs carry on waiting, so keep processing them
  if ( Sys::PersistSystem::get<Cmp::Persist::WormHoleWaitForPlayer>( reg() ).get_value() )
  {
    const entt::entity player_entity = Utils::Player::get_entity( reg() );
    if ( const auto *player_jump_cmp = reg().try_get<Cmp::PendingTeleport>( player_entity ); player_jump_cmp and not player_jump_cmp->event )
    {
      SPDLOG_INFO( "Flying player left the waiting wormhole's jump sequence" );
      reg().remove<Cmp::PendingTeleport>( player_entity );
      m_sound_bank.get_effect( "wormhole_jump" ).stop();
    }
    return false;
  }

  std::vector<entt::entity> abort_list;
  for ( auto [entity, jump_cmp] : reg().view<Cmp::PendingTeleport>().each() )
  {
    if ( not jump_cmp.event ) abort_list.push_back( entity );
  }
  if ( not abort_list.empty() )
  {
    SPDLOG_INFO( "Flying player aborted the wormhole jump sequence" );
    reg().remove<Cmp::PendingTeleport>( abort_list.begin(), abort_list.end() );
    m_sound_bank.get_effect( "wormhole_jump" ).stop();
  }
  return true;
}

void WormholeSystem::update_gravity_well( sf::Time dt )
{
  if ( Utils::Player::get_mortality( reg() ).state != Cmp::Player::Mortality::State::ALIVE ) return;
  // a flying player hovers over the wormhole, out of its reach
  if ( Utils::Player::is_flying( reg() ) ) return;

  const auto &player_pos = Utils::Player::get_position( reg() );
  const auto centre = find_gravity_well_containing( reg(), player_pos );
  if ( not centre ) return;

  const sf::Vector2f to_centre = *centre - player_pos.getCenter();
  const float distance = to_centre.length();
  if ( distance < kGravityWellDeadZonePx ) return;

  // never overshoot the centre, or the player would jitter back and forth across it
  const float force = Sys::PersistSystem::get<Cmp::Persist::GravityWellForce>( reg() ).get_value();
  const float step = std::min( force * dt.asSeconds(), distance );
  get_systems_event_queue().trigger( Events::PlayerPullEvent( to_centre / distance * step ) );
}

std::optional<sf::Vector2f> WormholeSystem::find_gravity_well_containing( entt::registry &reg, const Cmp::Position &pos )
{
  const float diameter = Sys::PersistSystem::get<Cmp::Persist::GravityWellDiameter>( reg ).get_value();
  const float force = Sys::PersistSystem::get<Cmp::Persist::GravityWellForce>( reg ).get_value();
  if ( diameter <= 0.f or force <= 0.f ) return std::nullopt;

  const float radius = diameter * 0.5f * Constants::kGridSizePxF.x;
  const sf::Vector2f actor_centre = pos.getCenter();
  for ( auto [wormhole_entity, wormhole_cmp, wh_pos_cmp] : reg.view<Cmp::Wormhole::Singularity, Cmp::Position>().each() )
  {
    const sf::Vector2f wh_centre = wh_pos_cmp.getCenter();
    if ( ( actor_centre - wh_centre ).lengthSquared() <= radius * radius ) return wh_centre;
  }
  return std::nullopt;
}

void WormholeSystem::spawn_wormhole( SpawnPhase phase )
{
  // 1. pick a random position component in the maze, exclude walls, doors, exits, and playable characters
  // 2. get the entity at that position
  unsigned long seed = 0;
  if ( phase == SpawnPhase::InitialSpawn ) seed = Sys::PersistSystem::get<Cmp::Persist::WormholeSeed>( reg() ).get_value();

  auto [spawn_entity, multiblock_pos] = find_spawn_location( seed );
  if ( spawn_entity == entt::null )
  {
    SPDLOG_ERROR( "Failed to find valid wormhole spawn position." );
    return;
  }

  // 3. Create the sprite
  const auto &wormhole_ss = Sys::SpriteStore::instance().get( "sprite.graveyard.hazard.wormhole" );
  Cmp::Wormhole::MultiBlock wormhole_block( multiblock_pos.position, wormhole_ss.sprite_size() );

  // clear_footprint destroys every entity occupying the footprint, including spawn_entity itself -
  // its handle is stale from this point on, so the wormhole's MultiBlock entity must be created fresh below.
  clear_footprint( wormhole_block );

  auto reserved_sm = m_reserved_sm.lock();
  auto uuid_cmp = Cmp::UUID::generate();

  // 4. add the wormhole components to a freshly created entity
  sf::Vector2f center_pos = multiblock_pos.position + Constants::kGridSizePxF;
  auto center_entity = reg().create();
  reg().emplace<Cmp::Position>( center_entity, center_pos, Constants::kGridSizePxF );
  reg().emplace<Cmp::Wormhole::Singularity>( center_entity );

  auto multiblock_entity = reg().create();
  reg().emplace<Cmp::Position>( multiblock_entity, multiblock_pos.position, wormhole_ss.sprite_size() );
  reg().emplace<Cmp::Wormhole::MultiBlock>( multiblock_entity, multiblock_pos.position, wormhole_ss.sprite_size() );
  reg().emplace<Cmp::AnimData>( multiblock_entity, Cmp::AnimData::Config{ .sprite_type = "sprite.graveyard.hazard.wormhole", .enabled = true } );
  reg().emplace<Cmp::UUID>( multiblock_entity, uuid_cmp.data );
  reg().emplace<Cmp::ZOrderValue>( multiblock_entity, multiblock_pos.position.y - 16 );

  Factory::Particle::add_wormhole_ps( reg(), "graveyard.wormhole.particles", 1.f, 25.f, uuid_cmp, wormhole_block.getCenter(), 5000.f );

  // reserve both wormhole entities so BombSystem's blast-arming sweep skips them
  if ( reserved_sm )
  {
    reserved_sm->insert( multiblock_entity, multiblock_pos );
    reserved_sm->insert( center_entity, reg().get<Cmp::Position>( center_entity ) );
  }

  SPDLOG_INFO( "Added {} to ({}, {}) with zorder: {}", wormhole_ss.type(), multiblock_pos.position.x, multiblock_pos.position.y,
               multiblock_pos.position.y - multiblock_pos.size.y );
}

void WormholeSystem::clear_footprint( const sf::FloatRect &bounds )
{
  auto reserved_sm = m_reserved_sm.lock();
  auto world_tile_sm = m_world_tile_sm.lock();
  std::vector<std::pair<entt::entity, Cmp::Position>> kill_list;
  for ( auto [entity, occupant_pos] : reg().view<Cmp::Position>().each() )
  {
    if ( not occupant_pos.findIntersection( bounds ) ) continue;
    // never destroy actors - e.g. a player flying over the wormhole isn't teleported, so can still be inside the footprint
    if ( reg().any_of<Cmp::Player::Character, Cmp::Npc::NPC>( entity ) ) continue;
    SPDLOG_DEBUG( "WH: #{}: {},{}", static_cast<uint32_t>( entity ), occupant_pos.x(), occupant_pos.y() );
    kill_list.emplace_back( entity, occupant_pos );
    SPDLOG_DEBUG( "Wormhole: clearing item at ({}, {})", occupant_pos.position.x, occupant_pos.position.y );
  }

  for ( const auto &[entity, occupant_pos] : kill_list )
  {
    if ( not reg().valid( entity ) ) continue;
    Factory::Obstacle::remove_obstacle( reg(), entity, Factory::Obstacle::DeleteExtras::Yes, reserved_sm );
    if ( world_tile_sm ) world_tile_sm->remove( entity, Cmp::Position( occupant_pos.position, Constants::kGridSizePxF ) );
    // a destroyed entity left in a navmesh makes its cell unwalkable (see PathFinding::is_walkable)
    for_each_npc_navmesh( [&]( PathFinding::SpatialHashGrid &navmesh ) { navmesh.remove( entity, occupant_pos ); } );
    // e.g. a dropped torch's flame, which would otherwise keep burning in the wormhole
    if ( reg().all_of<Cmp::WorldItem>( entity ) ) Factory::Particle::destroy_bound_particles( reg(), entity );
    reg().destroy( entity );
  }

  std::vector<sf::Vector2f> new_list;
  for ( const auto &[_, occupant_pos] : kill_list )
  {
    // only add unique positions
    const sf::Vector2f pos = occupant_pos.position;
    auto it = std::ranges::find( new_list, pos );
    if ( it == new_list.end() )
    {
      auto tile_entt = Factory::Obstacle::create_world_pos( reg(), pos );
      const Cmp::Position tile_pos( pos, Constants::kGridSizePxF );
      if ( world_tile_sm ) world_tile_sm->insert( tile_entt, tile_pos );
      // NPCs can only step onto a cell their navmesh holds an entity for, so the wormhole's footprint stays reachable
      for_each_npc_navmesh( [&]( PathFinding::SpatialHashGrid &navmesh ) { navmesh.insert( tile_entt, tile_pos ); } );
      new_list.push_back( pos );
    }
  }
}

void WormholeSystem::despawn_wormhole()
{
  auto reserved_sm = m_reserved_sm.lock();

  if ( auto entity = reg().view<Cmp::Wormhole::Singularity>().front(); entity != entt::null )
  {
    if ( auto *pos_cmp = reg().try_get<Cmp::Position>( entity ); pos_cmp && reserved_sm ) { reserved_sm->remove( entity, *pos_cmp ); }
    reg().destroy( entity );
  }

  if ( auto entity = reg().view<Cmp::Wormhole::MultiBlock>().front(); entity != entt::null )
  {
    Cmp::Wormhole::MultiBlock mb_cmp = reg().get<Cmp::Wormhole::MultiBlock>( entity );
    clear_footprint( mb_cmp );
    if ( reg().valid( entity ) )
    {
      if ( auto *pos_cmp = reg().try_get<Cmp::Position>( entity ); pos_cmp && reserved_sm ) { reserved_sm->remove( entity, *pos_cmp ); }
      reg().destroy( entity );
    }
  }

  for ( auto [ps_entt, ps_cmp, ps_uuid_cmp] : reg().view<Cmp::Particle::SpriteOwner, Cmp::UUID>().each() )
  {
    if ( ps_cmp.sprite->get_tag() == "graveyard.wormhole.particles" ) reg().destroy( ps_entt );
  }
}

std::pair<entt::entity, Cmp::Position> WormholeSystem::find_spawn_location( unsigned long initial_rng_seed )
{
  constexpr int kMaxAttempts = 1000;
  int attempts = 0;
  unsigned long new_rng_seed = initial_rng_seed;

  while ( attempts < kMaxAttempts )
  {
    auto [random_entity, random_pos] = Utils::Rnd::get_random_position(
        reg(), Utils::Rnd::IncludePack<Cmp::Obstacle>{}, Utils::Rnd::ExcludePack<Cmp::Wall, Cmp::Exit, Cmp::Player::Character, Cmp::Npc::NPC>{},
        new_rng_seed );

    const auto &wormhole_ms = Sys::SpriteStore::instance().get( "sprite.graveyard.hazard.wormhole" );
    Cmp::Wormhole::MultiBlock wormhole_block( random_pos.position, wormhole_ms.sprite_size() );
    auto wormhole_bounds = Cmp::RectBounds::scaled( wormhole_block, 1.f );

    // Check collisions with walls, graves, shrines, and positions reserved from algorithmic changes
    using Utils::Collision::any_intersects;
    auto reserved_sm = m_reserved_sm.lock();
    // clear_footprint() destroys everything under the wormhole, so its whole footprint must be free of world items (e.g. keys)
    auto item_sm = m_item_sm.lock();
    // inset by a pixel: query_rect() includes the next row/column when a rect ends exactly on a cell edge
    const sf::FloatRect footprint( wormhole_bounds.getBounds().position, wormhole_bounds.getBounds().size - sf::Vector2f( 1.f, 1.f ) );
    const bool covers_item = item_sm and not item_sm->query_rect( footprint ).empty();
    bool is_valid = not covers_item && not any_intersects<Cmp::Wall>( reg(), wormhole_bounds ) && not any_intersects<Cmp::Grave::Segment>( reg(), wormhole_bounds ) &&
                    not any_intersects<Cmp::Altar::Segment>( reg(), wormhole_bounds ) &&
                    not any_intersects<Cmp::Crypt::BuildingSegment>( reg(), wormhole_bounds ) &&
                    not any_intersects<Cmp::Hazard::FieldCell>( reg(), wormhole_bounds ) &&
                    ( not reserved_sm || reserved_sm->at( random_pos ).empty() );

    if ( is_valid )
    {
      if ( new_rng_seed != initial_rng_seed && initial_rng_seed > 0 )
      {
        SPDLOG_WARN( "Wormhole spawn: original seed {} was invalid, used seed {} instead (attempt {})", initial_rng_seed, new_rng_seed,
                     attempts + 1 );
      }
      return { random_entity, random_pos };
    }

    attempts++;
    if ( initial_rng_seed > 0 ) { new_rng_seed++; }
  }

  SPDLOG_ERROR( "Failed to find valid wormhole spawn location after {} attempts (original seed: {})", kMaxAttempts, initial_rng_seed );
  return { entt::null, Cmp::Position{ { 0.f, 0.f }, { 0.f, 0.f } } };
}

} // namespace Game::Sys