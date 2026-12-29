#include <Systems/Threats/FumeSystem.hpp>

#include <Components/Hazard/FumeCell.hpp>
#include <Components/Hazard/FumeCloud.hpp>
#include <Components/Hazard/GraveDampCell.hpp>
#include <Components/University/RoomDoor.hpp>
#include <Components/University/SteamVapourCell.hpp>
#include <Components/University/Wall.hpp>
#include <Components/Wall.hpp>
#include <Components/WorldTile.hpp>
#include <Events/SpawnFumesEvent.hpp>
#include <Utils/Cardinal.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/University.hpp>

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <unordered_set>
#include <vector>

namespace Game::Sys
{

namespace
{
//! @brief Shortest lifetime a newly spread cell may have: a cell with less life than this left to pass on spreads no
//!        further, so the cloud stops growing as its lifetime runs down (and never seeds cells that blink out at once).
constexpr sf::Time kMinSpreadLifetime = sf::seconds( 1.f );

//! @brief The grid cell `cell` as a Cmp::Position.
Cmp::Position cell_position( sf::Vector2i cell )
{
  return { Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF };
}
} // namespace

FumeSystem::FumeSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseSystem( reg, window, sound_bank )
{
  std::ignore = get_systems_event_queue()
                    .sink<Events::SpawnFumesEvent<Cmp::GraveDampCell>>()
                    .connect<&FumeSystem::on_spawn_fumes<Cmp::GraveDampCell>>( this );
  std::ignore = get_systems_event_queue()
                    .sink<Events::SpawnFumesEvent<Cmp::University::SteamVapourCell>>()
                    .connect<&FumeSystem::on_spawn_fumes<Cmp::University::SteamVapourCell>>( this );
}

void FumeSystem::init( const PathFinding::SpatialHashGridSharedPtr &world_tile_sm )
{
  m_world_tile_sm = world_tile_sm;
  // this system is shared by every scene: drop any cells indexed from the previous scene's registry
  rebuild_field_sm();
}

void FumeSystem::update( sf::Time dt )
{
  if ( reg().view<Cmp::FumeCloud>().empty() ) return;
  age_and_despawn( dt );
  spread( dt );
  advance_damage_ticks( dt );
}

template <typename FumeType>
void FumeSystem::on_spawn_fumes( const Events::SpawnFumesEvent<FumeType> &event )
{
  const auto cloud_entt = reg().create();
  reg().emplace<Cmp::FumeCloud>(
      cloud_entt,
      Cmp::FumeCloud{
          .origin = event.area.getCenter(),
          .radius_px = event.radius_px,
          .bounds = event.bounds,
          .spread_period = event.spread_period,
          .since_spread = sf::Time::Zero,
          .damage = event.damage,
          // so the first damage lands at once
          .player_tick = event.damage.interval,
          .npc_tick = event.damage.interval,
          .plant_tick = event.damage.interval,
      }
  );
  reg().emplace<FumeType>( cloud_entt );

  // every grid cell the area touches, e.g. a grave's whole footprint
  for ( const sf::Vector2i cell : Utils::Grid::cells( Utils::Grid::px_to_cells( event.area ) ) )
  {
    if ( has_fume_at( cell_position( cell ) ) ) continue;
    add_cell( cell, cloud_entt, event.lifetime );
  }
  SPDLOG_INFO( "Fumes released at [{}, {}]", event.area.getCenter().x, event.area.getCenter().y );
}

void FumeSystem::add_cell( sf::Vector2i cell, entt::entity cloud, sf::Time lifetime )
{
  const Cmp::Position pos = cell_position( cell );
  const auto entity = reg().create();
  reg().emplace<Cmp::Position>( entity, pos );
  reg().emplace<Cmp::FumeCell>( entity, cloud, lifetime );
  if ( reg().all_of<Cmp::GraveDampCell>( cloud ) ) reg().emplace<Cmp::GraveDampCell>( entity );
  if ( reg().all_of<Cmp::University::SteamVapourCell>( cloud ) ) reg().emplace<Cmp::University::SteamVapourCell>( entity );
  m_field_sm.insert( entity, pos );
}

void FumeSystem::spread( sf::Time dt )
{
  // the clouds due a spreading step this frame
  std::unordered_set<entt::entity> due;
  for ( auto [cloud_entt, cloud_cmp] : reg().view<Cmp::FumeCloud>().each() )
  {
    cloud_cmp.since_spread += dt;
    if ( cloud_cmp.since_spread < cloud_cmp.spread_period ) continue;
    cloud_cmp.since_spread = sf::Time::Zero;
    due.insert( cloud_entt );
  }
  if ( due.empty() ) return;

  // collect first: add_cell() grows the storage being iterated
  struct NewCell
  {
    sf::Vector2i cell;
    entt::entity cloud;
    sf::Time lifetime;
  };
  std::vector<NewCell> new_cells;
  for ( auto [fume_entt, fume_cmp, pos_cmp] : reg().view<Cmp::FumeCell, Cmp::Position>().each() )
  {
    if ( not fume_cmp.active or not due.contains( fume_cmp.field ) ) continue;
    // too little life left to pass on: the cloud stops growing here, the source outliving its edge
    const sf::Time remaining = fume_cmp.lifetime - fume_cmp.age;
    if ( remaining < kMinSpreadLifetime )
    {
      fume_cmp.active = false;
      continue;
    }
    const auto &cloud_cmp = reg().get<Cmp::FumeCloud>( fume_cmp.field );
    const sf::Vector2i cell = Utils::Grid::px_to_cell( pos_cmp.getCenter() );

    bool can_still_spread = false;
    for ( const Utils::Cardinal dir : Utils::Cardinal() )
    {
      const sf::Vector2i next = cell + dir.step();
      if ( cloud_cmp.bounds and not cloud_cmp.bounds->contains( next ) ) continue;
      if ( cloud_cmp.radius_px and ( Utils::Grid::cell_centre_px( next ) - cloud_cmp.origin ).length() > *cloud_cmp.radius_px ) continue;
      // blocked for now, but stays active so it flows through once the door is opened
      if ( Utils::University::closed_room_door_at( reg(), Utils::Grid::cell_centre_px( next ) ) != entt::null )
      {
        can_still_spread = true;
        continue;
      }
      const Cmp::Position candidate = cell_position( next );
      if ( has_fume_at( candidate ) or not is_open( candidate ) ) continue;
      if ( std::ranges::any_of( new_cells, [&]( const NewCell &queued ) { return queued.cell == next; } ) ) continue;

      can_still_spread = true;
      if ( m_spread_picker.gen() != 0 ) continue;
      // the cloud never outlives the parent: the edge thins out first
      const sf::Time lifetime = remaining - sf::seconds( m_lifetime_jitter.gen() );
      if ( lifetime < kMinSpreadLifetime ) continue;
      new_cells.push_back( { next, fume_cmp.field, lifetime } );
    }
    if ( not can_still_spread ) fume_cmp.active = false;
  }

  for ( const auto &new_cell : new_cells )
  {
    add_cell( new_cell.cell, new_cell.cloud, new_cell.lifetime );
  }
}

void FumeSystem::age_and_despawn( sf::Time dt )
{
  // a door closed over the fumes shuts them out of its doorway
  std::unordered_set<entt::entity> shut_out;
  for ( auto [door_entt, door_cmp, door_pos_cmp] : reg().view<Cmp::University::RoomDoor, Cmp::Position>().each() )
  {
    if ( door_cmp.open ) continue;
    for ( const auto entity : m_field_sm.at( door_pos_cmp ) )
    {
      if ( reg().valid( entity ) and reg().all_of<Cmp::FumeCell>( entity ) ) shut_out.insert( entity );
    }
  }

  std::vector<entt::entity> expired;
  std::unordered_set<entt::entity> live_clouds;
  for ( auto [fume_entt, fume_cmp] : reg().view<Cmp::FumeCell>().each() )
  {
    fume_cmp.age += dt;
    if ( fume_cmp.age >= fume_cmp.lifetime or shut_out.contains( fume_entt ) ) { expired.push_back( fume_entt ); }
    else { live_clouds.insert( fume_cmp.field ); }
  }
  for ( auto fume_entt : expired )
  {
    if ( const auto *pos_cmp = reg().try_get<Cmp::Position>( fume_entt ) ) m_field_sm.remove( fume_entt, *pos_cmp );
    reg().destroy( fume_entt );
  }

  std::vector<entt::entity> empty_clouds;
  for ( auto cloud_entt : reg().view<Cmp::FumeCloud>() )
  {
    if ( not live_clouds.contains( cloud_entt ) ) empty_clouds.push_back( cloud_entt );
  }
  reg().destroy( empty_clouds.begin(), empty_clouds.end() );
}

void FumeSystem::advance_damage_ticks( sf::Time dt )
{
  for ( auto [cloud_entt, cloud_cmp] : reg().view<Cmp::FumeCloud>().each() )
  {
    cloud_cmp.player_tick += dt;
    cloud_cmp.npc_tick += dt;
    cloud_cmp.plant_tick += dt;
  }
}

bool FumeSystem::has_fume_at( const Cmp::Position &pos ) const
{
  return std::ranges::any_of(
      m_field_sm.at( pos ),
      [&]( entt::entity entity ) { return reg().valid( entity ) and reg().all_of<Cmp::FumeCell>( entity ); }
  );
}

bool FumeSystem::is_open( const Cmp::Position &pos )
{
  const auto world_tile_sm = m_world_tile_sm.lock();
  if ( not world_tile_sm ) return false;
  bool has_tile = false;
  for ( auto entity : world_tile_sm->at( pos ) )
  {
    if ( not reg().valid( entity ) ) continue;
    if ( reg().any_of<Cmp::Wall, Cmp::University::Wall>( entity ) ) return false;
    if ( reg().all_of<Cmp::WorldTile>( entity ) ) has_tile = true;
  }
  return has_tile;
}

void FumeSystem::rebuild_field_sm()
{
  m_field_sm.clear();
  for ( auto [entity, fume_cmp, pos_cmp] : reg().view<Cmp::FumeCell, Cmp::Position>().each() )
  {
    m_field_sm.insert( entity, pos_cmp );
  }
}

} // namespace Game::Sys
