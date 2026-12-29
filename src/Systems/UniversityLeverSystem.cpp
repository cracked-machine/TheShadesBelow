#include <Audio/SoundBank.hpp>
#include <Components/AnimData.hpp>
#include <Components/Persistent/UniversityAdminPathColour.hpp>
#include <Components/Persistent/UniversityPipePathColour.hpp>
#include <Components/Persistent/UniversityWirePathColour.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/University/Apparatus.hpp>
#include <Components/University/Chest.hpp>
#include <Components/University/Lever.hpp>
#include <Components/University/LeverPath.hpp>
#include <Components/University/ObjectiveDoor.hpp>
#include <Components/ZOrderValue.hpp>
#include <Events/CreateItemEvent.hpp>
#include <Events/PlayerActionEvent.hpp>
#include <Events/UniversityDoorLockedEvent.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <Factory/PlayerFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Stores/ApparatusStore.hpp>
#include <Systems/UniversityLeverSystem.hpp>
#include <Utils/Player.hpp>

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <cstddef>
#include <tuple>
#include <vector>

namespace Game::Sys
{

UniversityLeverSystem::UniversityLeverSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : DoglegMarkerSystem( reg, window, sound_bank )
{
  std::ignore = get_systems_event_queue().sink<Events::PlayerActionEvent>().connect<&UniversityLeverSystem::on_player_action>( this );
}

void UniversityLeverSystem::init( const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &reserved_sm )
{
  m_npc_navmesh = npc_navmesh;
  m_reserved_sm = reserved_sm;
  // the scene re-inits on every entry, so keep each line's state
  for ( auto [path_entt, path_cmp] : reg().view<Cmp::University::LeverPath>().each() )
  {
    set_state( path_entt, path_cmp.state );
  }
}

void UniversityLeverSystem::on_player_action( const Events::PlayerActionEvent &event )
{
  if ( event.action != Events::PlayerActionEvent::GameActions::ACTIVATE ) return;
  try_door();
  try_lever();
  try_chest();
}

void UniversityLeverSystem::try_door()
{
  for ( auto [door_entt, door_cmp, door_pos_cmp] : reg().view<Cmp::University::ObjectiveDoor, Cmp::Position>().each() )
  {
    if ( not door_cmp.central or not Utils::Player::is_player_facing( reg(), door_pos_cmp ) ) continue;
    if ( const auto [_, inventory_type, _] = Utils::Player::get_inventory( reg() ); inventory_type == "item.theatrekey" )
    {
      Factory::Player::destroy_inventory( reg(), "item.theatrekey" );
      m_sound_bank.get_effect( "crypt_open" ).play();
      open_doors();
      return;
    }
    select_path();
    get_systems_event_queue().trigger( Events::UniversityDoorLockedEvent{ door_pos_cmp } );
    return;
  }
}

void UniversityLeverSystem::select_path()
{
  const auto path_view = reg().view<Cmp::University::LeverPath>();
  std::vector<entt::entity> unselected;
  for ( auto [path_entt, path_cmp] : path_view.each() )
  {
    // main paths follow the branch
    if ( path_cmp.target == entt::null ) continue;
    // picked once: trying the door again doesn't change it
    if ( path_cmp.state != Cmp::University::LeverPath::State::UNSELECTED ) return;
    unselected.push_back( path_entt );
  }
  if ( unselected.empty() ) return;
  const auto pick = static_cast<std::size_t>( Cmp::RandomInt{ 0, static_cast<int>( unselected.size() ) - 1 }.gen() );
  set_route_state( unselected.at( pick ), Cmp::University::LeverPath::State::SELECTED );
}

void UniversityLeverSystem::update( sf::Time dt )
{
  for ( auto [path_entt, path_cmp] : reg().view<Cmp::University::LeverPath>().each() )
  {
    if ( not path_cmp.unlock_in ) continue;
    *path_cmp.unlock_in -= dt;
    if ( *path_cmp.unlock_in > sf::Time::Zero ) continue;
    path_cmp.unlock_in.reset();
    m_sound_bank.get_effect( "secret" ).play();
    set_route_state( path_entt, Cmp::University::LeverPath::State::OPEN );
    open_doors();
  }
}

void UniversityLeverSystem::try_lever()
{
  entt::entity lever_entt = entt::null;
  for ( auto [candidate_entt, candidate_cmp, candidate_pos_cmp] : reg().view<Cmp::University::Lever, Cmp::Position>().each() )
  {
    // a pulled lever resets once its apparatus stops running
    if ( candidate_cmp.enabled or not Utils::Player::is_player_near( reg(), candidate_pos_cmp ) ) continue;
    lever_entt = candidate_entt;
    break;
  }
  if ( lever_entt == entt::null ) return;

  auto &lever_cmp = reg().get<Cmp::University::Lever>( lever_entt );
  lever_cmp.enabled = true;
  // clang-format off
  reg().emplace_or_replace<Cmp::AnimData>( lever_entt, Cmp::AnimData::Config{
        .sprite_type = "sprite.university.lever",
        .frame_index_offset = Cmp::University::Lever::kOpenSprite,
        .enabled = true,
  });
  // clang-format on
  m_sound_bank.get_effect( "crypt_lever_open" ).play();

  sf::Time unlock_delay = sf::Time::Zero;
  if ( auto *apparatus_cmp = reg().try_get<Cmp::University::Apparatus>( lever_cmp.apparatus ) )
  {
    apparatus_cmp->state = Cmp::University::Apparatus::State::WARMUP;
    apparatus_cmp->elapsed = sf::Time::Zero;
    apparatus_cmp->since_damage = sf::Time::Zero;
    unlock_delay = Sys::ApparatusStore::instance().get( apparatus_cmp->type ).unlock_delay;
  }

  // the selected lever also opens the doors, once the delay is up: its line stays red until then
  for ( auto [path_entt, path_cmp] : reg().view<Cmp::University::LeverPath>().each() )
  {
    if ( path_cmp.target != lever_entt or path_cmp.state != Cmp::University::LeverPath::State::SELECTED or path_cmp.unlock_in ) continue;
    path_cmp.unlock_in = unlock_delay;
    SPDLOG_INFO( "University doors open in {}s", unlock_delay.asSeconds() );
  }
}

void UniversityLeverSystem::try_chest()
{
  const auto path_entt = selected_path_nearby();
  if ( path_entt == entt::null ) return;
  const auto chest_entt = reg().get<Cmp::University::LeverPath>( path_entt ).target;
  if ( not reg().all_of<Cmp::University::Chest>( chest_entt ) ) return;

  // only give up the chest once the key exists: with no free cell to drop it on, the player can try again
  bool dropped = false;
  get_systems_event_queue().trigger( Events::CreateItemEvent( reg().get<Cmp::Position>( chest_entt ), "item.theatrekey", "drop_loot", 0.f,
                                                              /*spawn_nearby=*/true, /*max_instances=*/1, chest_entt,
                                                              [&dropped]( entt::entity ) { dropped = true; }, /*sting=*/true,
                                                              /*player_reward=*/true ) );
  if ( not dropped ) return;

  reg().get<Cmp::University::Chest>( chest_entt ).opened = true;
  m_sound_bank.get_effect( "crypt_chest_open" ).play();
  set_route_state( path_entt, Cmp::University::LeverPath::State::OPEN );
  clear_tile( chest_entt );
  SPDLOG_INFO( "University chest opened" );
}

entt::entity UniversityLeverSystem::selected_path_nearby()
{
  for ( auto [path_entt, path_cmp] : reg().view<Cmp::University::LeverPath>().each() )
  {
    // the other chests do nothing. Once used the state is OPEN, so a held key doesn't use it again
    if ( path_cmp.target == entt::null or path_cmp.state != Cmp::University::LeverPath::State::SELECTED ) continue;
    if ( Utils::Player::is_player_near( reg(), reg().get<Cmp::Position>( path_cmp.target ) ) ) return path_entt;
  }
  return entt::null;
}

void UniversityLeverSystem::open_doors()
{
  // copied: opening a door removes the component being viewed
  const auto door_view = reg().view<Cmp::University::ObjectiveDoor>();
  const std::vector<entt::entity> doors( door_view.begin(), door_view.end() );
  for ( const auto door_entt : doors )
  {
    clear_tile( door_entt );
    reg().remove<Cmp::University::ObjectiveDoor>( door_entt );
  }
  SPDLOG_INFO( "University doors opened: {} cells", doors.size() );
}

void UniversityLeverSystem::clear_tile( entt::entity tile_entt )
{
  Factory::Obstacle::remove_obstacle( reg(), tile_entt, Factory::Obstacle::DeleteExtras::No, m_reserved_sm.lock() );
  if ( const auto npc_navmesh = m_npc_navmesh.lock() ) { npc_navmesh->insert( tile_entt, reg().get<Cmp::Position>( tile_entt ) ); }
}

void UniversityLeverSystem::set_route_state( entt::entity branch_entt, Cmp::University::LeverPath::State state )
{
  const auto group = reg().get<Cmp::University::LeverPath>( branch_entt ).group;
  for ( auto [path_entt, path_cmp] : reg().view<Cmp::University::LeverPath>().each() )
  {
    const bool is_main_path = path_cmp.target == entt::null and path_cmp.group == group;
    if ( path_entt == branch_entt or is_main_path ) set_state( path_entt, state );
  }
}

sf::Color UniversityLeverSystem::color_of( const Cmp::University::LeverPath &path_cmp )
{
  using Path = Cmp::University::LeverPath;
  if ( path_cmp.state == Path::State::SELECTED ) return { 255, 0, 0 };
  if ( path_cmp.state == Path::State::OPEN ) return { 0, 255, 0 };
  switch ( path_cmp.group )
  {
    case Path::Group::PIPES:
      return Sys::PersistSystem::get<Cmp::Persist::UniversityPipePathColour>( reg() );
    case Path::Group::WIRES:
      return Sys::PersistSystem::get<Cmp::Persist::UniversityWirePathColour>( reg() );
    case Path::Group::ADMIN:
      break;
  }
  return Sys::PersistSystem::get<Cmp::Persist::UniversityAdminPathColour>( reg() );
}

void UniversityLeverSystem::set_state( entt::entity path_entt, Cmp::University::LeverPath::State state )
{
  constexpr float kLineThickness = 2.f;
  auto &path_cmp = reg().get<Cmp::University::LeverPath>( path_entt );
  path_cmp.state = state;
  const bool active = state != Cmp::University::LeverPath::State::UNSELECTED;
  reg().emplace_or_replace<Cmp::ZOrderValue>( path_entt, active ? Cmp::University::LeverPath::kActiveZOrder : Cmp::University::LeverPath::kZOrder );
  path_cmp.dogleg.color = color_of( path_cmp );
  build_line( path_cmp.vertices, path_cmp.dogleg, kLineThickness );
}

} // namespace Game::Sys
