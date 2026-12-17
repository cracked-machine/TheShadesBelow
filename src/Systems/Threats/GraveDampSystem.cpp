#include <Systems/Threats/GraveDampSystem.hpp>

#include <Components/Grave/PlantMultiBlock.hpp>
#include <Components/Hazard/GraveDampCell.hpp>
#include <Components/Health.hpp>
#include <Components/Npc/HazardDamage.hpp>
#include <Components/Persistent/GraveDampPlantDamage.hpp>
#include <Components/Persistent/GraveDampPlayerDamage.hpp>
#include <Components/Persistent/GraveDampDuration.hpp>
#include <Components/Persistent/GraveDampSpreadPeriod.hpp>
#include <Components/Persistent/GraveDampSpreadRadius.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Player/Mortality.hpp>
#include <Components/Player/TookDamage.hpp>
#include <Components/SceneSettings/CollisionDetection.hpp>
#include <Components/Stats/BaseAction.hpp>
#include <Components/Stats/PlayerStats.hpp>
#include <Components/Wall.hpp>
#include <Components/WorldTile.hpp>
#include <Events/PlantKilledEvent.hpp>
#include <Events/PlayerMortalityEvent.hpp>
#include <Events/SpawnGraveDampEvent.hpp>
#include <Audio/SoundBank.hpp>
#include <Systems/PersistSystem.hpp>
#include <Utils/Constants.hpp>
#include <Utils/HazardContact.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace Game::Sys
{

namespace
{
//! @brief Cardinal grid offsets the gas spreads along.
const std::array<sf::Vector2f, 4> kSpreadOffsets{ {
    { 0.f, -Constants::kGridSizePxF.y },
    { 0.f, Constants::kGridSizePxF.y },
    { Constants::kGridSizePxF.x, 0.f },
    { -Constants::kGridSizePxF.x, 0.f },
} };

//! @brief Shortest lifetime a newly spread cell is given, so the jitter never leaves a cell that blinks out at once.
constexpr sf::Time kMinSpreadLifetime = sf::seconds( 1.f );

//! @brief Time between damage ticks: the player loses Cmp::Persist::GraveDampPlayerDamage and every plant in
//! the gas Cmp::Persist::GraveDampPlantDamage.
constexpr sf::Time kDamageTick = sf::seconds( 1.f );
} // namespace

GraveDampSystem::GraveDampSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseSystem( reg, window, sound_bank )
{
  std::ignore = get_systems_event_queue().sink<Events::SpawnGraveDampEvent>().connect<&GraveDampSystem::on_spawn_grave_damp>( this );
}

void GraveDampSystem::init( const PathFinding::SpatialHashGridSharedPtr &world_tile_sm )
{
  m_world_tile_sm = world_tile_sm;
  m_spread_timer = sf::Time::Zero;
  m_dmg_timer = sf::Time::Zero;
  // this system is shared by every scene: drop any cells indexed from the previous scene's registry
  rebuild_field_sm();
}

void GraveDampSystem::update( sf::Time dt )
{
  age_and_despawn( dt );
  spread( dt );
  Utils::Hazard::damage_npcs_entering<Cmp::GraveDampCell>( reg(), get_systems_event_queue(), Cmp::Npc::HazardKind::GRAVE_DAMP );

  m_dmg_timer += dt;
  if ( m_dmg_timer < kDamageTick ) return;
  m_dmg_timer = sf::Time::Zero;
  if ( reg().view<Cmp::GraveDampCell>().empty() ) return;

  damage_player( Sys::PersistSystem::get<Cmp::Persist::GraveDampPlayerDamage>( reg() ).get_value() );
  damage_plants( Sys::PersistSystem::get<Cmp::Persist::GraveDampPlantDamage>( reg() ).get_value() );
}

void GraveDampSystem::on_spawn_grave_damp( const Events::SpawnGraveDampEvent &event )
{
  const sf::Time lifetime = sf::seconds( Sys::PersistSystem::get<Cmp::Persist::GraveDampDuration>( reg() ).get_value() );
  const sf::Vector2f origin = event.m_area.getCenter();

  // every grid cell the area touches, e.g. a grave's whole footprint
  const sf::Vector2i first_cell{ static_cast<int>( std::floor( event.m_area.position.x / Constants::kGridSizePxF.x ) ),
                                 static_cast<int>( std::floor( event.m_area.position.y / Constants::kGridSizePxF.y ) ) };
  const sf::Vector2f area_end = event.m_area.position + event.m_area.size;
  const sf::Vector2i end_cell{ static_cast<int>( std::ceil( area_end.x / Constants::kGridSizePxF.x ) ),
                               static_cast<int>( std::ceil( area_end.y / Constants::kGridSizePxF.y ) ) };
  for ( int y = first_cell.y; y < end_cell.y; ++y )
  {
    for ( int x = first_cell.x; x < end_cell.x; ++x )
    {
      const sf::Vector2f cell_pos{ static_cast<float>( x ) * Constants::kGridSizePxF.x, static_cast<float>( y ) * Constants::kGridSizePxF.y };
      const Cmp::Position pos( cell_pos, Constants::kGridSizePxF );
      if ( has_damp_at( pos ) ) continue;
      add_cell( cell_pos, origin, lifetime );
    }
  }
  SPDLOG_INFO( "GraveDamp released at [{}, {}]", origin.x, origin.y );
}

void GraveDampSystem::add_cell( sf::Vector2f cell_pos, sf::Vector2f origin, sf::Time lifetime )
{
  const Cmp::Position pos( cell_pos, Constants::kGridSizePxF );
  const auto entity = reg().create();
  reg().emplace<Cmp::Position>( entity, pos );
  reg().emplace<Cmp::GraveDampCell>( entity, origin, lifetime );
  m_field_sm.insert( entity, pos );
}

void GraveDampSystem::spread( sf::Time dt )
{
  m_spread_timer += dt;
  const sf::Time spread_period = sf::seconds( Sys::PersistSystem::get<Cmp::Persist::GraveDampSpreadPeriod>( reg() ).get_value() );
  if ( m_spread_timer < spread_period ) return;
  m_spread_timer = sf::Time::Zero;

  const float radius_px = static_cast<float>( Sys::PersistSystem::get<Cmp::Persist::GraveDampSpreadRadius>( reg() ).get_value() ) *
                          Constants::kGridSizePxF.x;

  // collect first: add_cell() grows the storage being iterated
  struct NewCell
  {
    sf::Vector2f pos;
    sf::Vector2f origin;
    sf::Time lifetime;
  };
  std::vector<NewCell> new_cells;
  for ( auto [damp_entt, damp_cmp, pos_cmp] : reg().view<Cmp::GraveDampCell, Cmp::Position>().each() )
  {
    if ( not damp_cmp.active ) continue;

    bool can_still_spread = false;
    for ( const auto &offset : kSpreadOffsets )
    {
      const Cmp::Position candidate( pos_cmp.position + offset, Constants::kGridSizePxF );
      if ( ( candidate.getCenter() - damp_cmp.origin ).length() > radius_px ) continue;
      if ( has_damp_at( candidate ) or not is_open( candidate ) ) continue;
      const bool already_queued = std::ranges::any_of( new_cells, [&]( const NewCell &cell ) { return cell.pos == candidate.position; } );
      if ( already_queued ) continue;

      can_still_spread = true;
      if ( m_spread_picker.gen() != 0 ) continue;
      // the cloud never outlives the parent: the edge thins out first
      const sf::Time remaining = damp_cmp.lifetime - damp_cmp.age - sf::seconds( m_lifetime_jitter.gen() );
      new_cells.push_back( { candidate.position, damp_cmp.origin, std::max( remaining, kMinSpreadLifetime ) } );
    }
    if ( not can_still_spread ) damp_cmp.active = false;
  }

  for ( const auto &cell : new_cells )
  {
    add_cell( cell.pos, cell.origin, cell.lifetime );
  }
}

void GraveDampSystem::age_and_despawn( sf::Time dt )
{
  std::vector<entt::entity> expired;
  for ( auto [damp_entt, damp_cmp] : reg().view<Cmp::GraveDampCell>().each() )
  {
    damp_cmp.age += dt;
    if ( damp_cmp.age >= damp_cmp.lifetime ) expired.push_back( damp_entt );
  }
  for ( auto damp_entt : expired )
  {
    if ( const auto *pos_cmp = reg().try_get<Cmp::Position>( damp_entt ) ) m_field_sm.remove( damp_entt, *pos_cmp );
    reg().destroy( damp_entt );
  }
}

void GraveDampSystem::damage_player( int damage )
{
  if ( damage <= 0 ) return;
  if ( not Utils::scene_setting<Cmp::SceneSettings::CollisionDetection>( reg() ).enabled ) return;
  // drifting over the gas - no damage
  if ( Utils::Player::is_flying( reg() ) ) return;

  for ( auto [pc_entt, player_cmp, player_stats_cmp, player_mort_cmp, player_pos_cmp] :
        reg().view<Cmp::Player::Character, Cmp::PlayerStats, Cmp::Player::Mortality, Cmp::Position>().each() )
  {
    // dont spam death events while the player is already dying or dead
    if ( player_mort_cmp.state != Cmp::Player::Mortality::State::ALIVE ) continue;
    if ( not overlaps_damp( player_pos_cmp ) ) continue;

    player_stats_cmp.apply( { Cmp::Stats::Health{ -damage }, {}, {}, {}, {}, {} } );
    player_mort_cmp.last_damage_cause = Cmp::Player::Mortality::State::SUFFOCATED;
    // flash the red vignette, see Sprites::RedVignetteShader
    reg().emplace_or_replace<Cmp::Player::TookDamage>( pc_entt );
    SPDLOG_DEBUG( "Applying GraveDamp damage {}", damage );

    m_sound_bank.get_effect( "cough" + std::to_string( m_cough_picker.gen() ) ).play();

    if ( player_stats_cmp.health() <= 0 )
    {
      get_systems_event_queue().trigger(
          Events::PlayerMortalityEvent( Cmp::Player::Mortality::State::SUFFOCATED, Utils::Player::get_position( reg() ) ) );
    }
  }
}

void GraveDampSystem::damage_plants( int damage )
{
  if ( damage <= 0 ) return;

  // collect first: a killed plant's handlers destroy entities, and may spawn reward items
  std::vector<entt::entity> plants;
  for ( auto [plant_entt, plant_mb_cmp, plant_health_cmp] : reg().view<Cmp::PlantMultiBlock, Cmp::Health>().each() )
  {
    if ( overlaps_damp( plant_mb_cmp ) ) plants.push_back( plant_entt );
  }
  for ( auto plant_entt : plants )
  {
    if ( not reg().valid( plant_entt ) ) continue;
    if ( not Utils::Player::apply_damage( reg(), plant_entt, static_cast<float>( damage ) ) ) continue;
    get_systems_event_queue().trigger( Events::PlantKilledEvent( plant_entt, Sys::ItemKey{}, Events::PlantKilledEvent::Cause::GRAVE_DAMP ) );
  }
}

bool GraveDampSystem::overlaps_damp( const sf::FloatRect &rect ) const
{
  // every grid cell the rect overlaps (edges that only touch don't count)
  const sf::Vector2i first_cell{ static_cast<int>( std::floor( rect.position.x / Constants::kGridSizePxF.x ) ),
                                 static_cast<int>( std::floor( rect.position.y / Constants::kGridSizePxF.y ) ) };
  const sf::Vector2f rect_end = rect.position + rect.size;
  const sf::Vector2i end_cell{ static_cast<int>( std::ceil( rect_end.x / Constants::kGridSizePxF.x ) ),
                               static_cast<int>( std::ceil( rect_end.y / Constants::kGridSizePxF.y ) ) };
  for ( int y = first_cell.y; y < end_cell.y; ++y )
  {
    for ( int x = first_cell.x; x < end_cell.x; ++x )
    {
      const Cmp::Position cell( { static_cast<float>( x ) * Constants::kGridSizePxF.x, static_cast<float>( y ) * Constants::kGridSizePxF.y },
                                Constants::kGridSizePxF );
      if ( has_damp_at( cell ) ) return true;
    }
  }
  return false;
}

bool GraveDampSystem::has_damp_at( const Cmp::Position &pos ) const
{
  return std::ranges::any_of( m_field_sm.at( pos ), [&]( entt::entity entity )
  { return reg().valid( entity ) and reg().all_of<Cmp::GraveDampCell>( entity ); } );
}

bool GraveDampSystem::is_open( const Cmp::Position &pos )
{
  const auto world_tile_sm = m_world_tile_sm.lock();
  if ( not world_tile_sm ) return false;
  bool has_tile = false;
  for ( auto entity : world_tile_sm->at( pos ) )
  {
    if ( not reg().valid( entity ) ) continue;
    if ( reg().all_of<Cmp::Wall>( entity ) ) return false;
    if ( reg().all_of<Cmp::WorldTile>( entity ) ) has_tile = true;
  }
  return has_tile;
}

void GraveDampSystem::rebuild_field_sm()
{
  m_field_sm.clear();
  for ( auto [entity, damp_cmp, pos_cmp] : reg().view<Cmp::GraveDampCell, Cmp::Position>().each() )
  {
    m_field_sm.insert( entity, pos_cmp );
  }
}

} // namespace Game::Sys
