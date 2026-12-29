#include <Audio/SoundBank.hpp>
#include <Components/AnimData.hpp>
#include <Components/Direction.hpp>
#include <Components/FootStepTimer.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Npc/NpcFootstep.hpp>
#include <Components/Npc/Watchman.hpp>
#include <Components/Npc/WatchmanSearchlight.hpp>
#include <Components/Particle/WatchmanGunfireParticleSprite.hpp>
#include <Components/Persistent/NpcWatchmanConeHalfAngle.hpp>
#include <Components/Persistent/NpcWatchmanConeLength.hpp>
#include <Components/Persistent/NpcWatchmanGunFireRate.hpp>
#include <Components/Persistent/NpcWatchmanGunReloadRate.hpp>
#include <Components/Persistent/NpcWatchmanGunShotCount.hpp>
#include <Components/Persistent/NpcWatchmanIdlePause.hpp>
#include <Components/Persistent/NpcWatchmanIdleWalkMax.hpp>
#include <Components/Persistent/NpcWatchmanSpawnCooldown.hpp>
#include <Components/Persistent/NpcWatchmanSpawnInfamy.hpp>
#include <Components/Persistent/NpcWatchmanSpawnMax.hpp>
#include <Components/Persistent/NpcWatchmanSpottedMemory.hpp>
#include <Components/Persistent/NpcWatchmanSweepAmplitude.hpp>
#include <Components/Persistent/NpcWatchmanSweepSpeed.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Player/Mortality.hpp>
#include <Components/Player/NoPath.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/SceneSettings/CollisionDetection.hpp>
#include <Components/SceneSettings/CurrentScene.hpp>
#include <Components/UUID.hpp>
#include <Components/University/Chest.hpp>
#include <Components/University/Desk.hpp>
#include <Components/University/Lever.hpp>
#include <Components/University/PassageKeyChest.hpp>
#include <Components/University/RoomDoor.hpp>
#include <Components/University/SecretPassage.hpp>
#include <Components/University/TntBarrel.hpp>
#include <Components/University/UtilityRoom.hpp>
#include <Components/Village/Path.hpp>
#include <Components/WeaponDamage.hpp>
#include <Events/CreateNpcEvent.hpp>
#include <Events/PlayerNoiseEvent.hpp>
#include <Events/WeaponHitEvent.hpp>
#include <Factory/ParticleFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <SceneControl/SceneData.hpp>
#include <Systems/ParticleSystem.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderSystem.hpp>
#include <Systems/Threats/WatchmanSystem.hpp>
#include <Utils/Cardinal.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Maths.hpp>
#include <Utils/Optimizations.hpp>
#include <Utils/Player.hpp>
#include <Utils/Sight.hpp>
#include <Utils/University.hpp>
#include <Utils/Utils.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <ranges>
#include <tuple>
#include <utility>
#include <vector>

#include <SFML/Audio/Sound.hpp>
#include <SFML/System/Angle.hpp>

#include <spdlog/spdlog.h>

namespace Game::Sys
{

WatchmanSystem::WatchmanSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseSystem( reg, window, sound_bank )
{
  SPDLOG_DEBUG( "WatchmanSystem initialized" );
  m_watchman_spawn_timer = sf::Time::Zero;
  std::ignore = get_systems_event_queue().sink<Events::PlayerNoiseEvent>().connect<&WatchmanSystem::on_player_noise_event>( this );
}

void WatchmanSystem::on_player_noise_event( const Events::PlayerNoiseEvent &event )
{
  const sf::Time spotted_memory = sf::seconds( Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanSpottedMemory>( reg() ).get_value() );
  const sf::View &world_view = RenderSystem::get_world_view();
  for ( auto [npc_entt, npc_cmp, npc_pos_cmp, searchlight_cmp] :
        reg().view<Cmp::Npc::Watchman, Cmp::Position, Cmp::Npc::WatchmanSearchlight>().each() )
  {
    // one already on the player has better things to look at
    if ( searchlight_cmp.locked_on_player or not Utils::is_visible_in_view( world_view, npc_pos_cmp ) ) continue;
    const auto noise_angle = Utils::Maths::angle( event.source - npc_pos_cmp.getCenter() );
    if ( not noise_angle ) continue;
    // remembered as where the player was last spotted, so update_searchlights() keeps the beam that way for a while
    searchlight_cmp.cancel_idle_walk();
    searchlight_cmp.last_spotted_angle = noise_angle->asRadians();
    searchlight_cmp.last_facing_angle = searchlight_cmp.last_spotted_angle;
    searchlight_cmp.spotted_memory_timer = spotted_memory;
  }
}

void WatchmanSystem::update( sf::Time dt )
{
  m_elapsed += dt;
  m_watchman_spawn_timer += dt;
  if ( m_watchman_spawn_timer.asSeconds() >= Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanSpawnCooldown>( reg() ).get_value() )
  {
    spawn_watchman();
    m_watchman_spawn_timer = sf::Time::Zero;
  }

  // walls block the beam, for spotting both the player and their footprints
  const std::vector<sf::FloatRect> sight_blockers = Utils::Sight::collect_blockers( reg() );
  update_searchlights( dt, sight_blockers );
  // after update_searchlights: uses this tick's cone direction and lock-on state
  update_footstep_tracking( sight_blockers );
  update_facing();

  if ( Utils::Player::get_mortality( reg() ).state == Cmp::Player::Mortality::State::ALIVE ) { update_gunfire( dt ); }

  // update the gunfire position so that it follows NPC
  for ( auto [npc_entt, npc_cmp, pos_cmp, uuid_cmp] : reg().view<Cmp::Npc::Watchman, Cmp::Position, Cmp::UUID>().each() )
  {
    Factory::Particle::update_position( reg(), uuid_cmp, pos_cmp.getCenter() );
  }

  check_gunfire_player_collision();
  check_gunfire_npc_collision();
}

void WatchmanSystem::update_facing()
{
  if ( Utils::Player::is_dowsingrod_active( reg() ) ) return;
  for ( auto [npc_entt, npc_cmp, searchlight_cmp, anim_cmp] : reg().view<Cmp::Npc::NPC, Cmp::Npc::WatchmanSearchlight, Cmp::AnimData>().each() )
  {
    // the sprites are south, north, east, west, see npc.json
    const auto &sprites = npc_cmp.sprite_type_list;
    if ( sprites.size() != 4 ) continue;
    const sf::Vector2f facing = searchlight_cmp.cone_direction;
    if ( std::abs( facing.x ) > std::abs( facing.y ) ) { anim_cmp.m_sprite_type = facing.x > 0 ? sprites[2] : sprites[3]; }
    else { anim_cmp.m_sprite_type = facing.y < 0 ? sprites[1] : sprites[0]; }
  }
}

void WatchmanSystem::update_searchlights( sf::Time dt, const std::vector<sf::FloatRect> &sight_blockers )
{
  const auto sweep_speed = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanSweepSpeed>( reg() ).get_value();
  const auto sweep_amplitude = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanSweepAmplitude>( reg() ).get_value();
  const auto cone_half_angle = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanConeHalfAngle>( reg() ).get_value();
  const auto cone_length = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanConeLength>( reg() ).get_value();
  const auto idle_pause = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanIdlePause>( reg() ).get_value();
  const int idle_walk_max = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanIdleWalkMax>( reg() ).get_value();
  const sf::Time spotted_memory = sf::seconds( Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanSpottedMemory>( reg() ).get_value() );
  const sf::Vector2f player_center = Utils::Player::get_position( reg() ).getCenter();

  // the player is in sight this tick: remember which way, and restart the memory
  auto remember_spotted = []( Cmp::Npc::WatchmanSearchlight &searchlight, sf::Vector2f to_player, sf::Time memory )
  {
    searchlight.last_spotted_angle = Utils::Maths::angle( to_player ).value_or( sf::Angle::Zero ).asRadians();
    searchlight.spotted_memory_timer = memory;
  };

  auto watchman_view = reg().view<Cmp::Npc::Watchman, Cmp::Position, Cmp::Direction, Cmp::Npc::WatchmanSearchlight>();
  for ( auto [npc_entt, npc_cmp, npc_pos_cmp, dir_cmp, searchlight_cmp] : watchman_view.each() )
  {
    const sf::Vector2f npc_center = npc_pos_cmp.getCenter();

    // the player close by (within kFacePlayerRangeCells, Chebyshev): turn to face them, even through walls (heard, not
    // seen). The sweep then centres on them; whether the beam actually catches them still depends on line of sight.
    const bool player_close = Utils::Maths::getChebyshevDistance( npc_center, player_center ) <=
                              static_cast<float>( kFacePlayerRangeCells ) * Constants::kGridSizePxF.x;
    if ( const auto player_angle = Utils::Maths::angle( player_center - npc_center );
         not searchlight_cmp.locked_on_player and player_close and player_angle.has_value() )
    {
      searchlight_cmp.cancel_idle_walk();
      searchlight_cmp.last_facing_angle = player_angle->asRadians();
      searchlight_cmp.idle_direction_timer = sf::Time::Zero;
    }
    else if ( auto facing_angle = Utils::Maths::angle( dir_cmp ); facing_angle.has_value() )
    {
      // actively moving (chasing or on an idle walk) — face the direction of travel, and reset the idle patrol timer
      // so a fresh pause starts once it stops again
      searchlight_cmp.last_facing_angle = facing_angle->asRadians();
      searchlight_cmp.idle_direction_timer = sf::Time::Zero;
    }
    else if ( not searchlight_cmp.locked_on_player and searchlight_cmp.spotted_memory_timer > sf::Time::Zero )
    {
      // lost the player — keep watching where they were last spotted for a while (Cmp::Persist::NpcWatchmanSpottedMemory)
      searchlight_cmp.last_facing_angle = searchlight_cmp.last_spotted_angle;
      searchlight_cmp.spotted_memory_timer -= dt;
      // memory gone: straight back to the idle direction changes, rather than waiting out another full pause
      searchlight_cmp.idle_direction_timer = searchlight_cmp.spotted_memory_timer > sf::Time::Zero ? sf::Time::Zero : sf::seconds( idle_pause );
    }
    else if ( not searchlight_cmp.locked_on_player )
    {
      // standing sentry — patrol the area: turn to the next cardinal direction, pause, walk that way, pause, repeat
      searchlight_cmp.idle_direction_timer += dt;
      if ( not searchlight_cmp.idle_direction_initialized or searchlight_cmp.idle_direction_timer.asSeconds() >= idle_pause )
      {
        if ( searchlight_cmp.idle_steps_planned > 0 )
        {
          searchlight_cmp.idle_steps_remaining = std::exchange( searchlight_cmp.idle_steps_planned, 0 );
        }
        else
        {
          if ( searchlight_cmp.idle_direction_initialized ) { ++searchlight_cmp.idle_direction; }
          searchlight_cmp.idle_direction_initialized = true;
          // drop what is left of a walk that never got going, e.g. pathfinding is blinded by the dowsing rod
          searchlight_cmp.idle_steps_remaining = 0;
          searchlight_cmp.idle_steps_planned = idle_walk_max > 0 ? Cmp::RandomInt( 1, idle_walk_max ).gen() : 0;

          searchlight_cmp.last_facing_angle = Utils::Maths::angle( searchlight_cmp.idle_direction.vector() ).value_or( sf::Angle::Zero ).asRadians();
        }
        searchlight_cmp.idle_direction_timer = sf::Time::Zero;
      }
    }
    // else: locked onto the player but not moving this tick (e.g. between pathfinding ticks) — hold last_facing_angle

    searchlight_cmp.sweep_phase = Utils::Maths::normalizeAngle( searchlight_cmp.sweep_phase + ( dt.asSeconds() * sweep_speed ) );
    const float swept_angle = searchlight_cmp.last_facing_angle + ( std::sin( searchlight_cmp.sweep_phase ) * sweep_amplitude );
    const sf::Vector2f swept_direction{ std::cos( swept_angle ), std::sin( swept_angle ) };

    const auto to_player = Utils::Maths::normalized( player_center - npc_center );
    const float dist_to_player = Utils::Maths::getEuclideanDistance( npc_center, player_center );

    if ( searchlight_cmp.locked_on_player )
    {
      // stay locked onto the player, tracking them directly, as long as they remain in cone range and
      // no wall comes between them — detection/pursuit works through other obstacles and multiblocks
      // (the Watchman "senses" them); only actually firing requires a clear shot, gated separately in update_gunfire.
      // Ducking behind a wall breaks the lock, leaving the Watchman to follow the player's footprints.
      if ( to_player.has_value() and dist_to_player < cone_length and not is_sight_blocked( sight_blockers, npc_center, player_center ) )
      {
        searchlight_cmp.cone_direction = *to_player;
        remember_spotted( searchlight_cmp, *to_player, spotted_memory );
      }
      else
      {
        searchlight_cmp.locked_on_player = false;
        searchlight_cmp.cone_direction = swept_direction;
      }
    }
    else
    {
      searchlight_cmp.cone_direction = swept_direction;
      // once the sweeping cone catches the player, lock the beam onto them and start pursuit —
      // walls block the beam, but other obstacles don't block detection, only gunfire
      if ( to_player.has_value() and Utils::Maths::is_point_in_cone( npc_center, swept_direction, cone_half_angle, cone_length, player_center ) and
           not is_sight_blocked( sight_blockers, npc_center, player_center ) )
      {
        searchlight_cmp.locked_on_player = true;
        searchlight_cmp.cancel_idle_walk();
        searchlight_cmp.cone_direction = *to_player;
        remember_spotted( searchlight_cmp, *to_player, spotted_memory );
      }
    }
  }
}

void WatchmanSystem::update_footstep_tracking( const std::vector<sf::FloatRect> &sight_blockers )
{
  const auto cone_half_angle = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanConeHalfAngle>( reg() ).get_value();
  const auto cone_length = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanConeLength>( reg() ).get_value();
  // NPC footprints (e.g. Dr Knox fleeing) aren't the player's trail: Watchmen ignore them
  auto footstep_view = reg().view<Cmp::FootStepTimer, Cmp::Position>( entt::exclude<Cmp::Npc::NpcFootstep> );

  for ( auto [npc_entt, npc_cmp, npc_pos_cmp, searchlight_cmp] :
        reg().view<Cmp::Npc::Watchman, Cmp::Position, Cmp::Npc::WatchmanSearchlight>().each() )
  {
    // chasing the player directly: footprints don't matter
    if ( searchlight_cmp.locked_on_player )
    {
      searchlight_cmp.footstep_target = entt::null;
      continue;
    }
    const sf::Vector2f npc_center = npc_pos_cmp.getCenter();

    // the trail went cold (the footprint faded away), or the Watchman has reached it
    if ( searchlight_cmp.footstep_target != entt::null )
    {
      const auto *target_pos_cmp = reg().valid( searchlight_cmp.footstep_target ) ? reg().try_get<Cmp::Position>( searchlight_cmp.footstep_target )
                                                                                  : nullptr;
      if ( not target_pos_cmp or Utils::Maths::getEuclideanDistance( npc_center, target_pos_cmp->getCenter() ) < Constants::kGridSizePxF.x )
      {
        searchlight_cmp.footstep_target = entt::null;
      }
    }

    // follow the freshest footprint the beam lights, if it is further along the trail than any followed so far.
    // Like detecting the player, walls block the beam but other obstacles don't.
    entt::entity freshest = entt::null;
    sf::Time freshest_time = searchlight_cmp.footstep_trail_time;
    for ( auto [footstep_entt, timer_cmp, footstep_pos_cmp] : footstep_view.each() )
    {
      const sf::Time created = m_elapsed - timer_cmp.m_elapsed;
      if ( created <= freshest_time ) continue;
      const sf::Vector2f footstep_center = footstep_pos_cmp.getCenter();
      if ( not Utils::Maths::is_point_in_cone( npc_center, searchlight_cmp.cone_direction, cone_half_angle, cone_length, footstep_center ) ) continue;
      if ( is_sight_blocked( sight_blockers, npc_center, footstep_center ) ) continue;
      freshest = footstep_entt;
      freshest_time = created;
    }
    if ( freshest != entt::null )
    {
      searchlight_cmp.footstep_target = freshest;
      searchlight_cmp.footstep_trail_time = freshest_time;
    }
    if ( searchlight_cmp.footstep_target != entt::null ) { searchlight_cmp.cancel_idle_walk(); }
  }
}

void WatchmanSystem::update_gunfire( sf::Time dt )
{
  const auto gun_fire_rate = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanGunFireRate>( reg() ).get_value();
  const auto gun_reload_rate = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanGunReloadRate>( reg() ).get_value();
  const auto cone_half_angle = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanConeHalfAngle>( reg() ).get_value();
  const auto cone_length = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanConeLength>( reg() ).get_value();
  const sf::Vector2f player_center = Utils::Player::get_position( reg() ).getCenter();

  for ( auto [npc_entt, npc_cmp, npc_pos_cmp, npc_uuid_cmp, searchlight_cmp] :
        reg().view<Cmp::Npc::Watchman, Cmp::Position, Cmp::UUID, Cmp::Npc::WatchmanSearchlight>().each() )
  {
    const bool player_in_cone = Utils::Maths::is_point_in_cone(
        npc_pos_cmp.getCenter(),
        searchlight_cmp.cone_direction,
        cone_half_angle,
        cone_length,
        player_center
    );
    const bool has_clear_shot = player_in_cone and has_line_of_sight( npc_pos_cmp.getCenter(), player_center );

    // Detection/pursuit works through obstacles, but cocking/firing requires an actual clear shot —
    // leaving the cone, or the player ducking behind an obstacle/multiblock, pauses (does not reset)
    // fire-rate/reload progress, so briefly breaking contact doesn't force the Watchman to restart
    // its cock/fire cycle.
    if ( not has_clear_shot ) continue;

    if ( not searchlight_cmp.gun_cocked )
    {
      if ( not searchlight_cmp.gun_ever_fired )
      {
        // fresh target acquisition — cock immediately, no reload delay before the first shot
        cock_gun( npc_pos_cmp );
        searchlight_cmp.gun_cocked = true;
        searchlight_cmp.gunfire_timer = sf::Time::Zero;
      }
      else
      {
        // reloading after a previous shot
        searchlight_cmp.gunfire_timer += dt;
        if ( searchlight_cmp.gunfire_timer.asSeconds() >= gun_reload_rate )
        {
          cock_gun( npc_pos_cmp );
          searchlight_cmp.gun_cocked = true;
          searchlight_cmp.gunfire_timer = sf::Time::Zero;
        }
      }
      continue;
    }

    // cocked, counting down to fire
    searchlight_cmp.gunfire_timer += dt;
    if ( searchlight_cmp.gunfire_timer.asSeconds() >= gun_fire_rate )
    {
      fire_gun( npc_pos_cmp, npc_uuid_cmp );
      searchlight_cmp.gun_cocked = false;
      searchlight_cmp.gun_ever_fired = true;
      searchlight_cmp.gunfire_timer = sf::Time::Zero;
    }
  }
}

bool WatchmanSystem::is_sight_blocked( const std::vector<sf::FloatRect> &sight_blockers, sf::Vector2f from, sf::Vector2f to )
{
  return std::ranges::any_of( sight_blockers, [&]( const sf::FloatRect &rect ) { return Utils::Maths::segment_intersects_rect( from, to, rect ); } );
}

bool WatchmanSystem::has_line_of_sight( sf::Vector2f from, sf::Vector2f to )
{
  for ( auto [blocker_entt, blocker_pos_cmp] : reg().view<Cmp::Player::NoPath, Cmp::Position>().each() )
  {
    if ( Utils::Maths::segment_intersects_rect( from, to, blocker_pos_cmp ) ) return false;
  }
  return true;
}

void WatchmanSystem::spawn_watchman()
{
  size_t watchman_npc_count = 0;
  for ( auto [npc_entt, npc_cmp] : reg().view<Cmp::Npc::NPC>().each() )
  {
    if ( reg().any_of<Cmp::Npc::Watchman>( npc_entt ) ) { watchman_npc_count++; }
  }

  auto max_spawn_limit = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanSpawnMax>( reg() ).get_value();
  auto infamy_spawn_threshold = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanSpawnInfamy>( reg() ).get_value();
  if ( watchman_npc_count < max_spawn_limit and Utils::Player::get_stats( reg() ).infamy() >= infamy_spawn_threshold )
  {
    if ( m_path_positions.empty() )
    {
      SPDLOG_WARN( "No levelgen 'path' cells to spawn a Watchman on" );
      return;
    }
    // Watchmen patrol the paths, so only spawn on a levelgen 'path' cell. Path cells are always in the reserved grid
    // (LevelGenerator reserves the path tiles), so the reserved grid can't veto the spawn cell here.
    auto player_view = reg().view<Cmp::Player::Character, Cmp::Position>();
    auto item_sm = m_item_sm.lock();
    auto hazard_sm = m_hazard_sm.lock();
    auto is_free_spawn_cell = [&]( const Cmp::Position &cell ) -> bool
    {
      // not on top of the player
      for ( auto player_entt : player_view )
      {
        if ( player_view.get<Cmp::Position>( player_entt ).findIntersection( cell ) ) return false;
      }
      // not on a dropped item or into a sinkhole/corruption cell
      if ( item_sm and not item_sm->at( cell ).empty() ) return false;
      if ( hazard_sm and not hazard_sm->at( cell ).empty() ) return false;
      return true;
    };

    std::vector<sf::Vector2f> watchman_centres;
    auto watchman_view = reg().view<Cmp::Npc::Watchman, Cmp::Position>();
    for ( auto npc_entt : watchman_view )
    {
      watchman_centres.push_back( watchman_view.get<Cmp::Position>( npc_entt ).getCenter() );
    }

    // best-candidate sampling: of a few random free path cells, take the one furthest from its nearest Watchman so
    // Watchmen spread out along the paths. More candidates spread them further; fewer keep spawns more random.
    constexpr int kSpawnCandidates = 12;
    Cmp::RandomInt path_picker( 0, static_cast<int>( m_path_positions.size() ) - 1 );
    std::optional<Cmp::Position> best_cell;
    float best_score = -1.f;
    for ( int _ : std::views::iota( 0, kSpawnCandidates ) )
    {
      const Cmp::Position cell( m_path_positions.at( static_cast<std::size_t>( path_picker.gen() ) ), Constants::kGridSizePxF );
      if ( not is_free_spawn_cell( cell ) ) continue;
      // with no Watchmen yet every free cell scores 0, so the first free candidate wins (a uniform random pick)
      float score = 0.f;
      if ( not watchman_centres.empty() )
      {
        score = std::numeric_limits<float>::max();
        for ( const auto &centre : watchman_centres )
        {
          score = std::min( score, ( cell.getCenter() - centre ).lengthSquared() );
        }
      }
      if ( score > best_score )
      {
        best_score = score;
        best_cell = cell;
      }
    }
    if ( not best_cell ) return;
    const Cmp::Position &rnd_pos_cmp = *best_cell;
    get_systems_event_queue().trigger( Events::CreateNpcEvent( "npc.nightwatchman", rnd_pos_cmp ) );
    SPDLOG_INFO( "Spawned Watchman at {},{}", rnd_pos_cmp.x(), rnd_pos_cmp.y() );
  }
}

void WatchmanSystem::set_graveyard_spawn_positions( const Scene::SceneData &scene_data )
{
  m_path_positions = scene_data.levelgen_positions( scene_data.path_tile_id() );
}

void WatchmanSystem::set_village_spawn_positions()
{
  m_path_positions.clear();
  for ( auto [path_entt, pos_cmp] : reg().view<Cmp::Village::Path, Cmp::Position>().each() )
  {
    m_path_positions.push_back( pos_cmp.position );
  }
}

void WatchmanSystem::set_university_spawn_positions( const Scene::SceneData &scene_data, const PathFinding::SpatialHashGrid &spatial_map )
{
  m_path_positions.clear();

  const auto [map_size_grid, map_size_px] = scene_data.map_size();
  const sf::FloatRect spawn_px = scene_data.get_spawn_area_bounds();
  const sf::IntRect spawn_cells{ Utils::Grid::px_to_cell( spawn_px.position ), Utils::Grid::px_to_cell( spawn_px.size ) };

  // Watchmen spawn in the corridors and main rooms (not the utility rooms or secret passages), but not in or right around the
  // spawn area, so none appears on top of the arriving player, nor in the authored rooms, which they never enter. One shut in a room knocks
  // its door down when it picks up the player's trail (see UniversityRoomDoorSystem)
  const sf::IntRect spawn_clear{ spawn_cells.position - sf::Vector2i{ 1, 1 }, spawn_cells.size + sf::Vector2i{ 2, 2 } };

  for ( const sf::Vector2i cell : Utils::Grid::cells( map_size_grid ) )
  {
    const entt::entity structure = Utils::University::structure_at( reg(), spatial_map, cell );
    if ( structure == entt::null or spawn_clear.contains( cell ) or Utils::University::is_objective_at( reg(), spatial_map, cell ) or
         reg().any_of<Cmp::University::UtilityRoom, Cmp::University::SecretPassage>( structure ) )
    {
      continue;
    }
    m_path_positions.push_back( Utils::Grid::cell_to_px( cell ) );
  }

  // nor on top of a lever, chest, desk, storage or room door
  for ( auto [lever_entt, lever_cmp, lever_pos_cmp] : reg().view<Cmp::University::Lever, Cmp::Position>().each() )
  {
    std::erase( m_path_positions, lever_pos_cmp.position );
  }
  for ( auto [chest_entt, chest_cmp, chest_pos_cmp] : reg().view<Cmp::University::Chest, Cmp::Position>().each() )
  {
    std::erase( m_path_positions, chest_pos_cmp.position );
  }
  for ( auto [desk_entt, desk_cmp, desk_pos_cmp] : reg().view<Cmp::University::Desk, Cmp::Position>().each() )
  {
    std::erase( m_path_positions, desk_pos_cmp.position );
  }
  for ( auto [barrel_entt, barrel_cmp, barrel_pos_cmp] : reg().view<Cmp::University::TntBarrel, Cmp::Position>().each() )
  {
    std::erase( m_path_positions, barrel_pos_cmp.position );
  }
  for ( auto [chest_entt, chest_cmp, chest_pos_cmp] : reg().view<Cmp::University::PassageKeyChest, Cmp::Position>().each() )
  {
    std::erase( m_path_positions, chest_pos_cmp.position );
  }
  for ( auto [door_entt, door_cmp, door_pos_cmp] : reg().view<Cmp::University::RoomDoor, Cmp::Position>().each() )
  {
    std::erase( m_path_positions, door_pos_cmp.position );
  }
}

void WatchmanSystem::spawn_max_watchmen()
{
  const auto max_spawn_limit = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanSpawnMax>( reg() ).get_value();
  auto watchman_view = reg().view<Cmp::Npc::Watchman>();
  // spawn_watchman() can come up empty (no free cell among its candidates), so allow a few extra attempts
  const std::size_t max_attempts = static_cast<std::size_t>( max_spawn_limit ) * 2;
  for ( std::size_t attempt = 0; attempt < max_attempts and watchman_view.size() < static_cast<std::size_t>( max_spawn_limit ); ++attempt )
  {
    spawn_watchman();
  }
  SPDLOG_INFO( "{}/{} Watchmen present after spawning to the max", watchman_view.size(), max_spawn_limit );
}

void WatchmanSystem::fire_gun( Cmp::Position &npc_pos_cmp, Cmp::UUID &npc_uuid_cmp )
{
  if ( not Utils::is_visible_in_view( Sys::RenderSystem::get_world_view(), npc_pos_cmp ) ) return;
  const auto shot_count = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanGunShotCount>( reg() ).get_value();
  Factory::Particle::add_watchman_gunfire_ps(
      m_reg,
      "watchman.gun.particle.shot",
      5.0,
      100.f,
      npc_uuid_cmp,
      npc_pos_cmp.getCenter(),
      50000,
      shot_count
  );
  if ( m_sound_bank.get_effect( "shotgun_fire" ).getStatus() != sf::Sound::Status::Playing ) m_sound_bank.get_effect( "shotgun_fire" ).play();
}

void WatchmanSystem::cock_gun( Cmp::Position &npc_pos_cmp )
{
  if ( not Utils::is_visible_in_view( Sys::RenderSystem::get_world_view(), npc_pos_cmp ) ) return;
  if ( m_sound_bank.get_effect( "shotgun_rack" ).getStatus() != sf::Sound::Status::Playing ) m_sound_bank.get_effect( "shotgun_rack" ).play();
}

void WatchmanSystem::check_gunfire_player_collision()
{
  if ( not Utils::scene_setting<Cmp::SceneSettings::CollisionDetection>( reg() ).enabled ) return;

  auto player_view = reg().view<Cmp::Player::Character, const Cmp::Position, Cmp::Player::Mortality>();
  for ( auto [player_entt, player_cmp, player_pos_cmp, player_mort_cmp] : player_view.each() )
  {
    // a dead or invulnerable player can't be hit, so leave the shot flying rather than spending it on them
    if ( player_mort_cmp.state != Cmp::Player::Mortality::State::ALIVE ) continue;
    if ( not player_cmp.skip_damage_cooldown_once and player_cmp.m_damage_cooldown_timer < player_cmp.damage_cooldown_timeout() ) continue;

    // the collision check also kills the particle that hit the player
    std::optional<sf::Vector2f> emitter_pos;
    for ( auto [ps_entt, gunfire_ps] : Sys::ParticleSystem::find( reg(), "watchman.gun.particle.shot" ) )
    {
      if ( gunfire_ps.get().check_particle_collision( player_pos_cmp ) ) emitter_pos = gunfire_ps.get().get_emitter_position();
    }
    if ( not emitter_pos ) continue;

    // PlayerSystem applies the watchman's projectile action, the damage cooldown and death
    get_systems_event_queue().trigger(
        Events::WeaponHitEvent( player_entt, Cmp::WeaponDamage::kGunKey, player_pos_cmp.getCenter() - *emitter_pos, "npc.nightwatchman" )
    );
  }
}

void WatchmanSystem::check_gunfire_npc_collision()
{
  if ( not Utils::scene_setting<Cmp::SceneSettings::CollisionDetection>( reg() ).enabled ) return;

  std::vector<Cmp::Particle::IParticleSprite *> gunfire_sprites;
  for ( auto [ps_entt, gunfire_ps] : Sys::ParticleSystem::find( reg(), "watchman.gun.particle.shot" ) )
  {
    if ( gunfire_ps.get().is_active() ) gunfire_sprites.push_back( &gunfire_ps.get() );
  }
  if ( gunfire_sprites.empty() ) return;

  // (npc, shot direction) pairs; the hits are applied after the view loop, as killing an NPC destroys it
  std::vector<std::pair<entt::entity, sf::Vector2f>> shot_npcs;
  for ( auto [npc_entt, npc_cmp, npc_pos_cmp] : reg().view<Cmp::Npc::NPC, Cmp::Position>( entt::exclude<Cmp::Npc::Watchman> ).each() )
  {
    // shots pass through NPCs the gun can't hurt (damage_from_weapon.gun of 0 in npc.json)
    if ( npc_cmp.damage_from_weapon.gun <= 0 ) continue;

    // the shot is drawn as a disc, so pad the NPC's hitbox by its radius: a shot that visibly overlaps the NPC hits it
    constexpr float kPad = Cmp::Particle::WatchmanGunfireParticleSprite::kShotRadius;
    sf::FloatRect hitbox = npc_pos_cmp;
    hitbox.position -= sf::Vector2f{ kPad, kPad };
    hitbox.size += sf::Vector2f{ kPad * 2.f, kPad * 2.f };

    // the collision check also kills the particle that hit the NPC
    std::optional<sf::Vector2f> emitter_pos;
    for ( auto *gunfire_sprite : gunfire_sprites )
    {
      if ( gunfire_sprite->check_particle_collision( hitbox ) ) emitter_pos = gunfire_sprite->get_emitter_position();
    }
    if ( emitter_pos ) shot_npcs.emplace_back( npc_entt, npc_pos_cmp.getCenter() - *emitter_pos );
  }

  // NpcSystem applies the hits: damage, knockback or death
  for ( auto [npc_entt, shot_direction] : shot_npcs )
  {
    SPDLOG_INFO( "NPC entity {} hit by Watchman gunfire", static_cast<int>( npc_entt ) );
    get_systems_event_queue().trigger( Events::WeaponHitEvent( npc_entt, Cmp::WeaponDamage::kGunKey, shot_direction, "npc.nightwatchman" ) );
  }
}

} // namespace Game::Sys
