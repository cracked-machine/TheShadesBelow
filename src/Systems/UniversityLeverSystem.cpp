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
#include <Components/University/LeverPathOutline.hpp>
#include <Components/University/LeverPathSparks.hpp>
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

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <tuple>
#include <vector>

namespace Game::Sys
{

namespace
{

//! @brief Thickness of a line in its group's color, in px. Also LINE_HALF_WIDTH in res/shaders/LeverGlow.frag.
constexpr float kLineThickness = 2.f;
//! @brief Width of the dark edge on each side of a line, in px.
constexpr float kOutlinePx = 1.f;
//! @brief The dark edge, so the group colors read against any floor. Opaque, as the legs overlap at the corners.
constexpr sf::Color kOutlineColor{ 20, 20, 20, 255 };

//! @brief Sparks spawned on an open line per second, per px of its length.
constexpr float kSparksPerPxPerSec = 1.f / 10.f;
//! @brief The shortest and longest a spark shows for, in seconds.
constexpr float kSparkMinLife = 0.5f;
constexpr float kSparkMaxLife = 1.1f;
//! @brief How far to the side of the line a spark may start, in px.
constexpr float kSparkScatter = 2.f;
//! @brief The slowest and fastest a spark rises, in px per second.
constexpr float kSparkMinRise = 4.f;
constexpr float kSparkMaxRise = 12.f;
//! @brief The fastest a spark drifts sideways, either way, in px per second.
constexpr float kSparkMaxDrift = 3.f;
//! @brief The most a spark's color is lightened towards white, as a share.
constexpr float kSparkMaxLighten = 0.6f;
//! @brief Size of a spark, in px.
constexpr float kSparkSize = 2.f;

//! @brief `color` lightened towards white by `share` (0..1).
sf::Color lighten( sf::Color color, float share )
{
  const auto mix = [share]( std::uint8_t channel ) {
    return static_cast<std::uint8_t>( static_cast<float>( channel ) + ( ( 255.f - static_cast<float>( channel ) ) * share ) );
  };
  return { mix( color.r ), mix( color.g ), mix( color.b ), color.a };
}

//! @brief Append a spark: a small square at its position, fading out over its life.
void append_spark( sf::VertexArray &vertices, const Cmp::University::LeverPathSparks::Spark &spark )
{
  // fades in quickly, then out over the rest of its life
  const float life = spark.age / spark.lifetime;
  const float strength = std::clamp( std::min( life * 8.f, 1.f - life ), 0.f, 1.f );
  sf::Color color = spark.color;
  color.a = static_cast<std::uint8_t>( static_cast<float>( color.a ) * strength );

  const sf::Vector2f tl = spark.position - sf::Vector2f{ kSparkSize * 0.5f, kSparkSize * 0.5f };
  const sf::Vector2f br = tl + sf::Vector2f{ kSparkSize, kSparkSize };
  const sf::Vector2f tr{ br.x, tl.y };
  const sf::Vector2f bl{ tl.x, br.y };
  for ( const auto &corner : std::array{ tl, tr, bl, bl, tr, br } )
    vertices.append( sf::Vertex{ .position = corner, .color = color } );
}

} // namespace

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
  rebuild_lines();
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
  // the pulled selected lever's route opens once its apparatus has warmed up
  std::vector<entt::entity> warmed_up;
  for ( auto [path_entt, path_cmp] : reg().view<Cmp::University::LeverPath>().each() )
  {
    if ( not path_cmp.awaiting_warmup ) continue;
    const auto *lever_cmp = reg().try_get<Cmp::University::Lever>( path_cmp.target );
    const auto *apparatus_cmp = lever_cmp ? reg().try_get<Cmp::University::Apparatus>( lever_cmp->apparatus ) : nullptr;
    if ( apparatus_cmp and apparatus_cmp->state == Cmp::University::Apparatus::State::WARMUP ) continue;
    path_cmp.awaiting_warmup = false;
    warmed_up.push_back( path_entt );
  }
  // after the view: setting the state rebuilds every line
  for ( const entt::entity path_entt : warmed_up )
  {
    set_route_state( path_entt, Cmp::University::LeverPath::State::OPEN );
  }

  update_sparks( dt );
  for ( auto [path_entt, path_cmp] : reg().view<Cmp::University::LeverPath>().each() )
  {
    if ( not path_cmp.unlock_in ) continue;
    *path_cmp.unlock_in -= dt;
    if ( *path_cmp.unlock_in > sf::Time::Zero ) continue;
    path_cmp.unlock_in.reset();
    m_sound_bank.get_effect( "secret" ).play();
    open_doors();
  }
}

void UniversityLeverSystem::update_sparks( sf::Time dt )
{
  for ( auto [sparks_entt, sparks_cmp] : reg().view<Cmp::University::LeverPathSparks>().each() )
  {
    sparks_cmp.vertices.clear();
    for ( auto &spark : sparks_cmp.sparks )
    {
      spark.age += dt;
      spark.position += spark.velocity * dt.asSeconds();
    }
    std::erase_if( sparks_cmp.sparks, []( const Cmp::University::LeverPathSparks::Spark &spark ) { return spark.age >= spark.lifetime; } );

    for ( auto [path_entt, path_cmp] : reg().view<Cmp::University::LeverPath>().each() )
    {
      spawn_sparks( path_cmp, sparks_cmp, dt );
    }

    for ( const auto &spark : sparks_cmp.sparks )
      append_spark( sparks_cmp.vertices, spark );
  }
}

void UniversityLeverSystem::spawn_sparks( Cmp::University::LeverPath &path_cmp, Cmp::University::LeverPathSparks &sparks_cmp, sf::Time dt )
{
  if ( path_cmp.state != Cmp::University::LeverPath::State::OPEN or path_cmp.vertices.getVertexCount() == 0 )
  {
    path_cmp.spark_spawn_debt = 0.f;
    return;
  }

  // a share of [lo, hi]
  const auto between = [this]( float lo, float hi ) { return lo + ( m_spark_rng.gen() * ( hi - lo ) ); };
  const float length = path_cmp.dogleg.length();
  path_cmp.spark_spawn_debt += length * kSparksPerPxPerSec * dt.asSeconds();
  for ( ; path_cmp.spark_spawn_debt >= 1.f; path_cmp.spark_spawn_debt -= 1.f )
  {
    const auto on_line = point_along( path_cmp.dogleg, m_spark_rng.gen() * length );
    if ( not on_line ) continue;
    sparks_cmp.sparks.push_back( {
        .position = *on_line + sf::Vector2f{ between( -kSparkScatter, kSparkScatter ), between( -kSparkScatter, kSparkScatter ) },
        .velocity = { between( -kSparkMaxDrift, kSparkMaxDrift ), -between( kSparkMinRise, kSparkMaxRise ) },
        .age = sf::Time::Zero,
        .lifetime = sf::seconds( between( kSparkMinLife, kSparkMaxLife ) ),
        .color = lighten( path_cmp.dogleg.color, between( 0.f, kSparkMaxLighten ) ),
    } );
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
  bool warming_up = false;
  if ( auto *apparatus_cmp = reg().try_get<Cmp::University::Apparatus>( lever_cmp.apparatus ) )
  {
    apparatus_cmp->state = Cmp::University::Apparatus::State::WARMUP;
    apparatus_cmp->elapsed = sf::Time::Zero;
    apparatus_cmp->since_damage = sf::Time::Zero;
    unlock_delay = Sys::ApparatusStore::instance().get( apparatus_cmp->type ).unlock_delay;
    warming_up = true;
  }

  // the selected lever also opens the doors, once the delay is up. Its route sparks once the apparatus has warmed up
  entt::entity opened_entt = entt::null;
  for ( auto [path_entt, path_cmp] : reg().view<Cmp::University::LeverPath>().each() )
  {
    if ( path_cmp.target != lever_entt or path_cmp.state != Cmp::University::LeverPath::State::SELECTED or path_cmp.unlock_in ) continue;
    path_cmp.unlock_in = unlock_delay;
    path_cmp.awaiting_warmup = warming_up;
    if ( not warming_up ) opened_entt = path_entt;
    SPDLOG_INFO( "University doors open in {}s", unlock_delay.asSeconds() );
  }
  // after the view: setting the state rebuilds every line
  if ( opened_entt != entt::null ) set_route_state( opened_entt, Cmp::University::LeverPath::State::OPEN );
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
  set_state( branch_entt, state );
  // only the main path pieces on its way to the door: the main path may fork towards other branches
  for ( const entt::entity piece_entt : reg().get<Cmp::University::LeverPath>( branch_entt ).main_path )
  {
    if ( reg().all_of<Cmp::University::LeverPath>( piece_entt ) ) set_state( piece_entt, state );
  }
  rebuild_lines();
}

void UniversityLeverSystem::rebuild_lines()
{
  using Path = Cmp::University::LeverPath;
  using Outline = Cmp::University::LeverPathOutline;
  const auto path_view = reg().view<Path>();
  const bool route_active = std::ranges::any_of( path_view, [&]( entt::entity path_entt ) {
    return path_view.get<Path>( path_entt ).state != Path::State::UNSELECTED;
  } );
  for ( auto [outline_entt, outline_cmp] : reg().view<Outline>().each() )
  {
    outline_cmp.vertices.clear();
    // only the active route's group still shows, so it follows the route's drawing order
    bool group_active = false;
    for ( auto [path_entt, path_cmp] : path_view.each() )
    {
      if ( path_cmp.group != outline_cmp.group ) continue;
      group_active = group_active or path_cmp.state != Path::State::UNSELECTED;
    }
    reg().emplace_or_replace<Cmp::ZOrderValue>( outline_entt, Outline::z_order( outline_cmp.group, group_active ) );
  }

  for ( auto [path_entt, path_cmp] : path_view.each() )
  {
    // once a route is chosen, it is the only line left showing
    path_cmp.glow_vertices.clear();
    if ( route_active and path_cmp.state == Path::State::UNSELECTED )
    {
      path_cmp.vertices.clear();
      continue;
    }
    path_cmp.dogleg.color = color_of( path_cmp );
    build_line( path_cmp.vertices, path_cmp.dogleg, kLineThickness );
    if ( path_cmp.state == Path::State::OPEN and path_cmp.target != entt::null ) build_route_glow( path_cmp );
    // all of a group's edges go in one shape under its lines, so where they meet they merge
    for ( auto [outline_entt, outline_cmp] : reg().view<Outline>().each() )
    {
      if ( outline_cmp.group == path_cmp.group ) append_line( outline_cmp.vertices, path_cmp.dogleg, kLineThickness + ( 2.f * kOutlinePx ), kOutlineColor );
    }
  }
}

void UniversityLeverSystem::build_route_glow( Cmp::University::LeverPath &branch_cmp )
{
  using Path = Cmp::University::LeverPath;
  // the route as one path, so its pieces meet as a corner or a straight run rather than overlapping ends
  Cmp::Player::Doglegs::Dogleg route{ .points = {}, .color = branch_cmp.dogleg.color };
  const auto add_piece = [&]( const Cmp::Player::Doglegs::Dogleg &piece )
  {
    if ( piece.points.empty() ) return;
    // pieces that don't join get their own glow
    if ( not route.points.empty() and ( route.points.back() - piece.points.front() ).length() > 0.5f )
    {
      append_halo( branch_cmp.glow_vertices, route, Path::kGlowRadius, route.color );
      route.points.clear();
    }
    const bool joins = not route.points.empty();
    route.points.insert( route.points.end(), piece.points.begin() + ( joins ? 1 : 0 ), piece.points.end() );
  };
  for ( const entt::entity piece_entt : branch_cmp.main_path )
  {
    if ( const auto *piece_cmp = reg().try_get<Path>( piece_entt ) ) add_piece( piece_cmp->dogleg );
  }
  add_piece( branch_cmp.dogleg );
  append_halo( branch_cmp.glow_vertices, route, Path::kGlowRadius, route.color );
}

sf::Color UniversityLeverSystem::color_of( const Cmp::University::LeverPath &path_cmp )
{
  using Path = Cmp::University::LeverPath;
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
  auto &path_cmp = reg().get<Cmp::University::LeverPath>( path_entt );
  path_cmp.state = state;
  const bool active = state != Cmp::University::LeverPath::State::UNSELECTED;
  reg().emplace_or_replace<Cmp::ZOrderValue>( path_entt, Cmp::University::LeverPath::z_order( path_cmp.group, active ) );
}

} // namespace Game::Sys
