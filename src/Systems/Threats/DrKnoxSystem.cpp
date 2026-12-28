#include <Components/Direction.hpp>
#include <Components/LerpPosition.hpp>
#include <Components/Npc/Drknox.hpp>
#include <Components/Npc/Footprint.hpp>
#include <Components/Npc/LerpSpeed.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Npc/NpcFootstep.hpp>
#include <Components/Persistent/NpcDrKnoxSpeedMultiplier.hpp>
#include <Components/Player/MovementLock.hpp>
#include <Components/Position.hpp>
#include <Components/RectBounds.hpp>
#include <Components/SceneSettings/Footsteps.hpp>
#include <Components/Village/Building.hpp>
#include <Components/Village/Path.hpp>
#include <Components/Village/UniversityEntrance.hpp>
#include <Events/DrKnoxConfrontedEvent.hpp>
#include <Events/DrKnoxFleeEvent.hpp>
#include <Events/TooltipClosedEvent.hpp>
#include <Factory/FootstepFactory.hpp>
#include <PathFinding/AStar.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <SceneControl/Events/SceneManagerEvent.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Threats/DrKnoxSystem.hpp>
#include <Utils/Compass.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Npc.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <entt/entity/registry.hpp>
#include <entt/signal/dispatcher.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstdint>
#include <queue>
#include <unordered_map>

namespace Game::Sys
{

namespace
{

//! @brief The 8-connected steps of the route search: Dr Knox walks diagonally too, like his PathFinding::QueryCompass::BOTH
//! in Utils::Npc::pathfind_toward(). Straight steps come first so that, among equally short routes, the breadth-first
//! search settles on the straighter one.
constexpr std::array<Utils::Compass, 8> kRouteSteps{
    Utils::Compass::East,      Utils::Compass::West,      Utils::Compass::South,     Utils::Compass::North,
    Utils::Compass::SouthEast, Utils::Compass::NorthEast, Utils::Compass::SouthWest, Utils::Compass::NorthWest,
};

//! @brief A grid cell as a hash key.
std::int64_t cell_key( sf::Vector2i cell )
{
  return ( static_cast<std::int64_t>( cell.x ) << 32 ) | static_cast<std::uint32_t>( cell.y );
}

} // namespace

DrKnoxSystem::DrKnoxSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank,
                            entt::dispatcher &scenemanager_event_dispatcher )
    : BaseSystem( reg, window, sound_bank ),
      m_scenemanager_event_dispatcher( scenemanager_event_dispatcher )
{
  std::ignore = get_systems_event_queue().sink<Events::TooltipClosedEvent>().connect<&DrKnoxSystem::on_tooltip_closed>( this );
}

void DrKnoxSystem::reset()
{
  m_phase = Phase::ANNOUNCE;
  m_head_start_remaining.reset();
  m_pathfinding_timer = sf::Time::Zero;
  m_university_entered = false;
  m_confronted = false;
  m_route.clear();
}

void DrKnoxSystem::update( sf::Time dt )
{
  switch ( m_phase )
  {
    case Phase::ANNOUNCE:
    {
      // nowhere to flee to without a university, so Dr Knox stays put
      const auto knox_entt = find_knox();
      if ( knox_entt == entt::null or find_university() == entt::null ) break;
      // the tooltip doesn't pause the game: Dr Knox and the player are both held for as long as it is shown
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

entt::entity DrKnoxSystem::find_university()
{
  for ( auto [university_entt, building_cmp, entrance_cmp] : reg().view<Cmp::Village::Building, Cmp::Village::UniversityEntrance>().each() )
  {
    return university_entt;
  }
  return entt::null;
}

void DrKnoxSystem::start_flee( entt::entity knox_entt )
{
  SPDLOG_INFO( "Dr Knox is fleeing to the university" );
  reg().emplace_or_replace<Cmp::Npc::LerpSpeed>( knox_entt, flee_speed() );
  plan_route( knox_entt, find_university() );

  // hold both Dr Knox and the player still for as long as his tooltip is shown
  reg().emplace_or_replace<Cmp::Player::MovementLock>( knox_entt );
  const auto player_entt = Utils::Player::get_entity( reg() );
  reg().emplace_or_replace<Cmp::Player::MovementLock>( player_entt );
  Utils::Player::get_direction( reg() ) = Cmp::Direction{ { 0.f, 0.f } };
  m_head_start_remaining = m_head_start;
  m_pathfinding_timer = sf::seconds( kPathfindingInterval ); // first step straight away
}

void DrKnoxSystem::plan_route( entt::entity knox_entt, entt::entity university_entt )
{
  m_route.clear();
  const auto navmesh = m_path_navmesh.lock();
  if ( not navmesh )
  {
    SPDLOG_WARN( "No village path navmesh: Dr Knox ignores the paths" );
    return;
  }

  const auto &[building_cmp, entrance_cmp] = reg().get<Cmp::Village::Building, Cmp::Village::UniversityEntrance>( university_entt );
  const sf::IntRect university_interior = building_cmp.interior_cells();
  const sf::Vector2i start = Utils::Grid::px_to_cell( reg().get<Cmp::Position>( knox_entt ).position );
  const sf::Vector2i goal = Utils::Grid::px_to_cell( entrance_cmp.get_inside_px() );

  // breadth-first from where he stands (which needn't be a path cell) over the route cells, recording each cell's parent
  std::unordered_map<std::int64_t, sf::Vector2i> parents;
  parents.emplace( cell_key( start ), start );
  std::queue<sf::Vector2i> frontier;
  frontier.push( start );
  bool found = start == goal;
  while ( not found and not frontier.empty() )
  {
    const sf::Vector2i cell = frontier.front();
    frontier.pop();
    for ( const Utils::Compass dir : kRouteSteps )
    {
      const sf::Vector2i next = cell + dir.step();
      if ( parents.contains( cell_key( next ) ) or not is_route_cell( *navmesh, university_interior, next ) ) continue;
      parents.emplace( cell_key( next ), cell );
      if ( next == goal )
      {
        found = true;
        break;
      }
      frontier.push( next );
    }
  }
  if ( not found )
  {
    SPDLOG_WARN( "Dr Knox ({}, {}) has no path to the university: he ignores the paths", start.x, start.y );
    return;
  }

  // walk back from the goal; the start cell (where he already stands) is left out
  for ( sf::Vector2i cell = goal; cell != start; cell = parents.at( cell_key( cell ) ) )
  {
    m_route.push_front( cell );
  }
}

bool DrKnoxSystem::is_route_cell( const PathFinding::SpatialHashGrid &navmesh, const sf::IntRect &university_interior, sf::Vector2i cell )
{
  const Cmp::Position cell_pos( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF );
  if ( not PathFinding::is_walkable( reg(), navmesh, cell_pos ) ) return false;
  if ( university_interior.contains( cell ) ) return true;
  return std::ranges::any_of( navmesh.at( cell_pos ), [&]( entt::entity entt ) { return reg().all_of<Cmp::Village::Path>( entt ); } );
}

bool DrKnoxSystem::step_to( entt::entity knox_entt, sf::Vector2i cell )
{
  const sf::Vector2f next_position = Utils::Grid::cell_to_px( cell );
  if ( const auto *footprint_cmp = reg().try_get<Cmp::Npc::Footprint>( knox_entt );
       footprint_cmp and Utils::Npc::next_cells_occupied( reg(), knox_entt, *footprint_cmp, next_position ) )
  {
    return false;
  }

  const sf::Vector2f step = next_position - reg().get<Cmp::Position>( knox_entt ).position;
  if ( step == sf::Vector2f{ 0.f, 0.f } ) return false;
  reg().emplace_or_replace<Cmp::Direction>( knox_entt, Cmp::Direction( step.normalized() ) );
  reg().emplace_or_replace<Cmp::LerpPosition>( knox_entt, next_position, reg().get<Cmp::Npc::LerpSpeed>( knox_entt ).speed );
  return true;
}

void DrKnoxSystem::update_head_start( sf::Time dt )
{
  if ( not m_head_start_remaining ) return;
  *m_head_start_remaining -= dt;
  if ( *m_head_start_remaining > sf::Time::Zero ) return;

  reg().remove<Cmp::Player::MovementLock>( Utils::Player::get_entity( reg() ) );
  if ( const auto knox_entt = find_knox(); knox_entt != entt::null ) { reg().remove<Cmp::Player::MovementLock>( knox_entt ); }
  m_head_start_remaining.reset();
}

void DrKnoxSystem::update_flee( sf::Time dt )
{
  m_pathfinding_timer += dt;
  // held for the tooltip: the timer keeps running so he sets off the moment he's released
  if ( const auto knox_entt = find_knox(); knox_entt != entt::null and reg().all_of<Cmp::Player::MovementLock>( knox_entt ) ) return;
  if ( m_pathfinding_timer.asSeconds() < kPathfindingInterval ) return;
  m_pathfinding_timer = sf::Time::Zero;

  const auto knox_entt = find_knox();
  const auto university_entt = find_university();
  const auto navmesh = m_npc_navmesh.lock();
  if ( knox_entt == entt::null or university_entt == entt::null or not navmesh ) return;

  // stay slightly faster than the player, whatever their current speed (e.g. tachycardia)
  reg().get<Cmp::Npc::LerpSpeed>( knox_entt ).speed = flee_speed();

  // let any step in progress finish first
  if ( const auto *lerp_cmp = reg().try_get<Cmp::LerpPosition>( knox_entt ); lerp_cmp and lerp_cmp->m_lerp_factor < 1.f ) return;

  const auto &[building_cmp, entrance_cmp] = reg().get<Cmp::Village::Building, Cmp::Village::UniversityEntrance>( university_entt );
  const Cmp::Position &knox_pos_cmp = reg().get<Cmp::Position>( knox_entt );

  // through the doorway, then on into the building: he only vanishes once he is wholly inside it
  const auto inside = building_cmp.interior().findIntersection( knox_pos_cmp );
  if ( inside and inside->size == knox_pos_cmp.size )
  {
    despawn( knox_entt, university_entt );
    return;
  }

  // along the planned route: the cell he is standing on is behind him
  const sf::Vector2i knox_cell = Utils::Grid::px_to_cell( knox_pos_cmp.position );
  while ( not m_route.empty() and m_route.front() == knox_cell )
  {
    m_route.pop_front();
  }
  // knocked off his route somehow (it's one cardinal or diagonal step at a time): plan afresh from where he is
  if ( not m_route.empty() )
  {
    const sf::Vector2i step = m_route.front() - knox_cell;
    if ( std::max( std::abs( step.x ), std::abs( step.y ) ) != 1 ) { plan_route( knox_entt, university_entt ); }
  }
  if ( not m_route.empty() )
  {
    if ( step_to( knox_entt, m_route.front() ) ) { add_footstep( knox_entt ); }
    return;
  }

  // no route planned: straight for the doorway, then in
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
  if ( not Utils::scene_setting<Cmp::SceneSettings::Footsteps>( reg() ).npc ) return;
  const auto &footstep_sprite = reg().get<Cmp::Npc::NPC>( knox_entt ).footstep_sprite;
  if ( not footstep_sprite ) return;

  // left in the cell he is stepping off, facing the way he is going
  const auto &[pos_cmp, dir_cmp] = reg().get<Cmp::Position, Cmp::Direction>( knox_entt );
  const auto footstep_entt = Factory::Footstep::create( reg(), pos_cmp, dir_cmp, *footstep_sprite );
  if ( footstep_entt != entt::null ) { reg().emplace<Cmp::Npc::NpcFootstep>( footstep_entt ); }
}

void DrKnoxSystem::despawn( entt::entity knox_entt, entt::entity university_entt )
{
  SPDLOG_INFO( "Dr Knox has reached the university" );
  if ( auto navmesh = m_npc_navmesh.lock() ) { navmesh->remove( knox_entt, reg().get<Cmp::Position>( knox_entt ) ); }
  reg().destroy( knox_entt );
  reg().get<Cmp::Village::UniversityEntrance>( university_entt ).set_open( true );
  m_phase = Phase::GONE;
}

void DrKnoxSystem::check_entrance_collision()
{
  if ( m_university_entered ) return;
  // no scene transitions mid-flight - the player must land and walk in
  if ( Utils::Player::is_flying( reg() ) ) return;
  const auto university_entt = find_university();
  if ( university_entt == entt::null ) return;
  const auto &[building_cmp, entrance_cmp] = reg().get<Cmp::Village::Building, Cmp::Village::UniversityEntrance>( university_entt );
  if ( not entrance_cmp.is_open() ) return;

  // shrink the doorway bounds slightly for better UX
  const sf::Vector2f doorway_px = building_cmp.m_doorways.at( entrance_cmp.get_doorway_index() );
  const auto doorway_bounds = Cmp::RectBounds::scaled( doorway_px, Constants::kGridSizePxF, 0.1f, Cmp::RectBounds::ScaleAxis::XY );
  if ( not Utils::Player::get_position( reg() ).findIntersection( doorway_bounds.getBounds() ) ) return;

  m_university_entered = true;
  m_scenemanager_event_dispatcher.enqueue<Events::SceneManagerEvent>( Events::SceneManagerEvent::Type::ENTER_UNIVERSITY );
}

void DrKnoxSystem::check_confrontation()
{
  if ( m_confronted ) return;
  const auto knox_entt = find_knox();
  if ( knox_entt == entt::null ) return;
  const auto &knox_pos = reg().get<Cmp::Position>( knox_entt );
  const auto knox_hitbox = Cmp::RectBounds::scaled( knox_pos.position, Constants::kGridSizePxF, 3.f );
  if ( not knox_hitbox.findIntersection( Utils::Player::get_position( reg() ) ) ) return;
  get_systems_event_queue().trigger( Events::DrKnoxConfrontedEvent{ knox_pos } );
}

void DrKnoxSystem::on_tooltip_closed( const Events::TooltipClosedEvent &event )
{
  if ( event.id != "drknox_confronted" or m_confronted ) return;
  SPDLOG_INFO( "Dr Knox has been confronted: returning to the village" );
  m_confronted = true;
  m_scenemanager_event_dispatcher.enqueue<Events::SceneManagerEvent>( Events::SceneManagerEvent::Type::EXIT_UNIVERSITY );
}

void DrKnoxSystem::close_university_entrance()
{
  const auto university_entt = find_university();
  if ( university_entt == entt::null ) return;
  reg().get<Cmp::Village::UniversityEntrance>( university_entt ).set_open( false );
}

std::optional<sf::Vector2f> DrKnoxSystem::get_university_exit_px()
{
  const auto university_entt = find_university();
  if ( university_entt == entt::null ) return std::nullopt;
  const auto &[building_cmp, entrance_cmp] = reg().get<Cmp::Village::Building, Cmp::Village::UniversityEntrance>( university_entt );
  // the inside cell is one step through the doorway: the outside cell is one step back the other way
  const sf::Vector2f doorway_px = building_cmp.m_doorways.at( entrance_cmp.get_doorway_index() );
  return doorway_px + ( doorway_px - entrance_cmp.get_inside_px() );
}

float DrKnoxSystem::flee_speed()
{
  const float multiplier = Sys::PersistSystem::get<Cmp::Persist::NpcDrKnoxSpeedMultiplier>( reg() ).get_value();
  return Utils::Player::get_movement_speed( reg() ) / Constants::kGridSizePxF.x * multiplier;
}

} // namespace Game::Sys
