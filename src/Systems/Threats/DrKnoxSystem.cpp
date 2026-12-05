#include <Components/Direction.hpp>
#include <Components/LerpPosition.hpp>
#include <Components/Npc/Drknox.hpp>
#include <Components/Npc/LerpSpeed.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Npc/NpcFootstep.hpp>
#include <Components/Persistent/NpcDrKnoxSpeedMultiplier.hpp>
#include <Components/Player/MovementLock.hpp>
#include <Components/Position.hpp>
#include <Components/RectBounds.hpp>
#include <Components/SceneSettings/Footsteps.hpp>
#include <Components/Village/Building.hpp>
#include <Components/Village/SchoolEntrance.hpp>
#include <Events/DrKnoxFleeEvent.hpp>
#include <Factory/FootstepFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <SceneControl/Events/SceneManagerEvent.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Threats/DrKnoxSystem.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Npc.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <entt/entity/registry.hpp>
#include <entt/signal/dispatcher.hpp>
#include <spdlog/spdlog.h>

namespace Game::Sys
{

void DrKnoxSystem::reset()
{
  m_phase = Phase::ANNOUNCE;
  m_head_start_remaining.reset();
  m_pathfinding_timer = sf::Time::Zero;
  m_school_entered = false;
}

void DrKnoxSystem::update( sf::Time dt )
{
  switch ( m_phase )
  {
    case Phase::ANNOUNCE:
    {
      // nowhere to flee to without a school, so Dr Knox stays put
      const auto knox_entt = find_knox();
      if ( knox_entt == entt::null or find_school() == entt::null ) break;
      // the tooltip doesn't pause the game: Dr Knox sets off straight away, while the player is held for the head start
      // the tooltip is shown for as long as the head start lasts
      get_systems_event_queue().trigger( Events::DrKnoxFleeEvent{ reg().get<Cmp::Position>( knox_entt ) } );
      start_flee( knox_entt );
      m_phase = Phase::FLEE;
      update_flee( dt );
      break;
    }
    case Phase::FLEE: update_flee( dt ); break;
    case Phase::GONE: break;
  }

  update_head_start( dt );
  check_entrance_collision();
}

entt::entity DrKnoxSystem::find_knox()
{
  for ( auto [knox_entt, knox_cmp, pos_cmp] : reg().view<Cmp::Npc::Drknox, Cmp::Position>().each() )
  {
    return knox_entt;
  }
  return entt::null;
}

entt::entity DrKnoxSystem::find_school()
{
  for ( auto [school_entt, building_cmp, entrance_cmp] : reg().view<Cmp::Village::Building, Cmp::Village::SchoolEntrance>().each() )
  {
    return school_entt;
  }
  return entt::null;
}

void DrKnoxSystem::start_flee( entt::entity knox_entt )
{
  SPDLOG_INFO( "Dr Knox is fleeing to the school" );
  reg().emplace_or_replace<Cmp::Npc::LerpSpeed>( knox_entt, flee_speed() );

  // the head start: hold the player still while Dr Knox gets going
  const auto player_entt = Utils::Player::get_entity( reg() );
  reg().emplace_or_replace<Cmp::Player::MovementLock>( player_entt );
  Utils::Player::get_direction( reg() ) = Cmp::Direction{ { 0.f, 0.f } };
  m_head_start_remaining = m_head_start;
  m_pathfinding_timer = sf::seconds( kPathfindingInterval ); // first step straight away
}

void DrKnoxSystem::update_head_start( sf::Time dt )
{
  if ( not m_head_start_remaining ) return;
  *m_head_start_remaining -= dt;
  if ( *m_head_start_remaining > sf::Time::Zero ) return;

  reg().remove<Cmp::Player::MovementLock>( Utils::Player::get_entity( reg() ) );
  m_head_start_remaining.reset();
}

void DrKnoxSystem::update_flee( sf::Time dt )
{
  m_pathfinding_timer += dt;
  if ( m_pathfinding_timer.asSeconds() < kPathfindingInterval ) return;
  m_pathfinding_timer = sf::Time::Zero;

  const auto knox_entt = find_knox();
  const auto school_entt = find_school();
  const auto navmesh = m_npc_navmesh.lock();
  if ( knox_entt == entt::null or school_entt == entt::null or not navmesh ) return;

  // stay slightly faster than the player, whatever their current speed (e.g. tachycardia)
  reg().get<Cmp::Npc::LerpSpeed>( knox_entt ).speed = flee_speed();

  // let any step in progress finish first
  if ( const auto *lerp_cmp = reg().try_get<Cmp::LerpPosition>( knox_entt ); lerp_cmp and lerp_cmp->m_lerp_factor < 1.f ) return;

  const auto &[building_cmp, entrance_cmp] = reg().get<Cmp::Village::Building, Cmp::Village::SchoolEntrance>( school_entt );
  const Cmp::Position &knox_pos_cmp = reg().get<Cmp::Position>( knox_entt );

  // through the doorway, then on into the building: he only vanishes once he is wholly inside it
  const auto inside = building_cmp.interior().findIntersection( knox_pos_cmp );
  if ( inside and inside->size == knox_pos_cmp.size )
  {
    despawn( knox_entt, school_entt );
    return;
  }

  const sf::Vector2f doorway_px = building_cmp.m_doorways.at( entrance_cmp.get_doorway_index() );
  const sf::Vector2f target_px = knox_pos_cmp.position == doorway_px ? entrance_cmp.get_inside_px() : doorway_px;
  const Cmp::Position target_pos( target_px, Constants::kGridSizePxF );

  // keep running even once he has outpaced the view
  const auto result = Utils::Npc::pathfind_toward( reg(), *navmesh, target_pos, knox_entt, false, false, /*always_pathfind=*/true, nullptr,
                                                   /*closest_if_unreachable=*/true );
  if ( result == Utils::Npc::PathfindResult::Moved ) { add_footstep( knox_entt ); }
}

void DrKnoxSystem::add_footstep( entt::entity knox_entt )
{
  if ( not Utils::scene_setting<Cmp::SceneSettings::Footsteps>( reg() ).enabled ) return;
  const auto &footstep_sprite = reg().get<Cmp::Npc::NPC>( knox_entt ).footstep_sprite;
  if ( not footstep_sprite ) return;

  // left in the cell he is stepping off, facing the way he is going
  const auto &[pos_cmp, dir_cmp] = reg().get<Cmp::Position, Cmp::Direction>( knox_entt );
  const auto footstep_entt = Factory::Footstep::create( reg(), pos_cmp, dir_cmp, *footstep_sprite );
  if ( footstep_entt != entt::null ) { reg().emplace<Cmp::Npc::NpcFootstep>( footstep_entt ); }
}

void DrKnoxSystem::despawn( entt::entity knox_entt, entt::entity school_entt )
{
  SPDLOG_INFO( "Dr Knox has reached the school" );
  if ( auto navmesh = m_npc_navmesh.lock() ) { navmesh->remove( knox_entt, reg().get<Cmp::Position>( knox_entt ) ); }
  reg().destroy( knox_entt );
  reg().get<Cmp::Village::SchoolEntrance>( school_entt ).set_open( true );
  m_phase = Phase::GONE;
}

void DrKnoxSystem::check_entrance_collision()
{
  if ( m_school_entered ) return;
  // no scene transitions mid-flight - the player must land and walk in
  if ( Utils::Player::is_flying( reg() ) ) return;
  const auto school_entt = find_school();
  if ( school_entt == entt::null ) return;
  const auto &[building_cmp, entrance_cmp] = reg().get<Cmp::Village::Building, Cmp::Village::SchoolEntrance>( school_entt );
  if ( not entrance_cmp.is_open() ) return;

  // shrink the doorway bounds slightly for better UX
  const sf::Vector2f doorway_px = building_cmp.m_doorways.at( entrance_cmp.get_doorway_index() );
  const auto doorway_bounds = Cmp::RectBounds::scaled( doorway_px, Constants::kGridSizePxF, 0.1f, Cmp::RectBounds::ScaleAxis::XY );
  if ( not Utils::Player::get_position( reg() ).findIntersection( doorway_bounds.getBounds() ) ) return;

  m_school_entered = true;
  m_scenemanager_event_dispatcher.enqueue<Events::SceneManagerEvent>( Events::SceneManagerEvent::Type::ENTER_SCHOOL );
}

float DrKnoxSystem::flee_speed()
{
  const float multiplier = Sys::PersistSystem::get<Cmp::Persist::NpcDrKnoxSpeedMultiplier>( reg() ).get_value();
  return Utils::Player::get_movement_speed( reg() ) / Constants::kGridSizePxF.x * multiplier;
}

} // namespace Game::Sys
