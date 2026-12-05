#include <Audio/SoundBank.hpp>
#include <Components/Horse/MultiBlock.hpp>
#include <Components/Horse/Segment.hpp>
#include <Components/LerpPosition.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Player/NoPath.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/Village/Building.hpp>
#include <Components/Village/Path.hpp>
#include <Events/HorseFoundEvent.hpp>
#include <Events/PlayerActionEvent.hpp>
#include <Events/TooltipClosedEvent.hpp>
#include <Factory/MultiblockFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <SceneControl/Events/SceneManagerEvent.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Systems/VillageHorseSystem.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Player.hpp>

#include <entt/entity/registry.hpp>
#include <entt/signal/dispatcher.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

namespace Game::Sys
{

namespace
{

//! @brief The horse's sprite: the graveyard cart horse.
constexpr const char *kHorseSprite{ "sprite.graveyard.horse" };

} // namespace

VillageHorseSystem::VillageHorseSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank,
                                        entt::dispatcher &scenemanager_event_dispatcher )
    : BaseSystem( reg, window, sound_bank ),
      m_scenemanager_event_dispatcher( scenemanager_event_dispatcher )
{
  std::ignore = get_systems_event_queue().sink<Events::PlayerActionEvent>().connect<&VillageHorseSystem::on_player_action>( this );
  std::ignore = get_systems_event_queue().sink<Events::TooltipClosedEvent>().connect<&VillageHorseSystem::on_tooltip_closed>( this );
}

void VillageHorseSystem::init( const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &ghost_navmesh,
                               const PathFinding::SpatialHashGridSharedPtr &player_navmesh, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
                               const PathFinding::SpatialHashGridSharedPtr &item_sm, const PathFinding::SpatialHashGridSharedPtr &world_tile_sm )
{
  m_npc_navmesh = npc_navmesh;
  m_ghost_navmesh = ghost_navmesh;
  m_player_navmesh = player_navmesh;
  m_reserved_sm = reserved_sm;
  m_item_sm = item_sm;
  m_world_tile_sm = world_tile_sm;
}

void VillageHorseSystem::spawn( sf::Vector2u map_grid_size )
{
  if ( not reg().view<Cmp::Horse::MultiBlock>().empty() ) return;

  const Sprites::SpriteSheet &ss = Sys::SpriteStore::instance().get( Sys::SpriteKey( kHorseSprite ) );
  const sf::Vector2i footprint = ss.get_grid_size();
  const int map_w = static_cast<int>( map_grid_size.x );
  const int map_h = static_cast<int>( map_grid_size.y );
  const sf::IntRect map_cells{ { 0, 0 }, { map_w, map_h } };
  auto index = [&]( sf::Vector2i cell ) { return static_cast<std::size_t>( cell.y * map_w + cell.x ); };

  std::vector<bool> path_cells( static_cast<std::size_t>( map_w * map_h ), false );
  for ( const auto &[path_entt, pos_cmp] : reg().view<Cmp::Village::Path, Cmp::Position>().each() )
  {
    const sf::Vector2i cell = Utils::Grid::px_to_cell( pos_cmp.position );
    if ( map_cells.contains( cell ) ) { path_cells.at( index( cell ) ) = true; }
  }
  auto is_path = [&]( sf::Vector2i cell ) { return map_cells.contains( cell ) and path_cells.at( index( cell ) ); };

  // every cell of the footprint is free ground, and at least one is beside a path, so the horse can be seen and reached
  auto is_candidate = [&]( sf::Vector2i top_left )
  {
    bool beside_path = false;
    static constexpr std::array<sf::Vector2i, 4> kCardinals{ sf::Vector2i{ 1, 0 }, sf::Vector2i{ -1, 0 }, sf::Vector2i{ 0, 1 }, sf::Vector2i{ 0, -1 } };
    for ( int dy = 0; dy < footprint.y; ++dy )
    {
      for ( int dx = 0; dx < footprint.x; ++dx )
      {
        const sf::Vector2i cell = top_left + sf::Vector2i{ dx, dy };
        if ( not map_cells.contains( cell ) or is_path( cell ) or not is_free_ground( cell ) ) return false;
        beside_path = beside_path or std::ranges::any_of( kCardinals, [&]( sf::Vector2i offset ) { return is_path( cell + offset ); } );
      }
    }
    return beside_path;
  };

  std::vector<sf::Vector2i> candidates;
  for ( int cy = 0; cy < map_h; ++cy )
  {
    for ( int cx = 0; cx < map_w; ++cx )
    {
      if ( is_candidate( { cx, cy } ) ) { candidates.emplace_back( cx, cy ); }
    }
  }
  if ( candidates.empty() )
  {
    SPDLOG_WARN( "No free ground beside a village path for the horse: the game can't be completed" );
    return;
  }

  const sf::Vector2i cell = candidates.at( static_cast<std::size_t>( Cmp::RandomInt{ 0, static_cast<int>( candidates.size() ) - 1 }.gen() ) );
  const sf::Vector2f pos_px = Utils::Grid::cell_to_px( cell );
  const auto reserved_sm = m_reserved_sm.lock();
  const auto world_tile_sm = m_world_tile_sm.lock();
  const auto [horse_entt, segment_entts] = Factory::Multiblock::add_multiblock_with_segments<Cmp::Horse::MultiBlock, Cmp::Horse::Segment>(
      reg(), pos_px, ss, 0, 0, reserved_sm.get(), world_tile_sm.get() );
  sync_navmeshes( horse_entt );
  SPDLOG_INFO( "Placed the horse at ({}, {})", pos_px.x, pos_px.y );
}

std::optional<sf::FloatRect> VillageHorseSystem::get_horse_bounds()
{
  for ( auto [horse_entt, horse_cmp] : reg().view<Cmp::Horse::MultiBlock>().each() )
  {
    return horse_cmp;
  }
  return std::nullopt;
}

void VillageHorseSystem::update()
{
  // a frame without ACTIVATE means E was released: the next ACTIVATE is a new press
  if ( not m_activate_seen ) { m_activate_held = false; }
  m_activate_seen = false;
}

void VillageHorseSystem::on_player_action( const Events::PlayerActionEvent &ev )
{
  if ( ev.action != Events::PlayerActionEvent::GameActions::ACTIVATE ) return;
  // one action per key press, not per frame the key is held
  m_activate_seen = true;
  if ( m_activate_held ) return;
  m_activate_held = true;

  if ( m_found ) return;
  // no scene transitions mid-flight - the player must land first
  if ( Utils::Player::is_flying( reg() ) ) return;
  for ( auto [horse_entt, horse_cmp] : reg().view<Cmp::Horse::MultiBlock>().each() )
  {
    if ( not Utils::Player::is_player_facing( reg(), horse_cmp ) ) continue;

    auto &neigh = m_sound_bank.get_effect( "horse_neigh" );
    if ( neigh.getStatus() != sf::Sound::Status::Playing ) { neigh.play(); }
    // raised again on the next press if the tooltip couldn't be shown: the game only ends once it has been read
    get_systems_event_queue().trigger( Events::HorseFoundEvent{ horse_cmp } );
    return;
  }
}

void VillageHorseSystem::on_tooltip_closed( const Events::TooltipClosedEvent &event )
{
  if ( event.id != "horse_found" or m_found ) return;
  SPDLOG_INFO( "Player found their horse: the game is complete" );
  m_found = true;
  m_scenemanager_event_dispatcher.enqueue<Events::SceneManagerEvent>( Events::SceneManagerEvent::Type::GAME_COMPLETE );
}

bool VillageHorseSystem::is_free_ground( sf::Vector2i cell )
{
  const Cmp::Position pos( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF );
  const auto world_tile_sm = m_world_tile_sm.lock();
  if ( world_tile_sm and world_tile_sm->at( pos ).empty() ) return false;
  const auto reserved_sm = m_reserved_sm.lock();
  if ( reserved_sm and not reserved_sm->at( pos ).empty() ) return false;
  const auto player_navmesh = m_player_navmesh.lock();
  if ( player_navmesh and not player_navmesh->at( pos ).empty() ) return false;
  const auto item_sm = m_item_sm.lock();
  if ( item_sm and not item_sm->at( pos ).empty() ) return false;
  for ( const auto &[building_entt, building_cmp] : reg().view<Cmp::Village::Building>().each() )
  {
    if ( building_cmp.footprint_cells().contains( cell ) ) return false;
  }

  // nobody standing on it, or stepping onto it
  if ( Utils::Player::get_position( reg() ).findIntersection( pos ) ) return false;
  for ( const auto &[npc_entt, npc_cmp, npc_pos_cmp] : reg().view<Cmp::Npc::NPC, Cmp::Position>().each() )
  {
    if ( npc_pos_cmp.findIntersection( pos ) ) return false;
    if ( const auto *lerp_cmp = reg().try_get<Cmp::LerpPosition>( npc_entt );
         lerp_cmp and sf::FloatRect( lerp_cmp->m_target, npc_pos_cmp.size ).findIntersection( pos ) )
    {
      return false;
    }
  }
  return true;
}

void VillageHorseSystem::sync_navmeshes( entt::entity horse_entt )
{
  const auto &horse_cmp = reg().get<Cmp::Horse::MultiBlock>( horse_entt );
  const auto npc_navmesh = m_npc_navmesh.lock();
  const auto ghost_navmesh = m_ghost_navmesh.lock();
  const auto player_navmesh = m_player_navmesh.lock();
  for ( auto [segment_entt, segment_cmp, pos_cmp] : reg().view<Cmp::Horse::Segment, Cmp::Position>().each() )
  {
    if ( not pos_cmp.findIntersection( horse_cmp ) ) continue;
    // only the segments the sprite's collision mask blocks
    if ( not reg().all_of<Cmp::Player::NoPath>( segment_entt ) ) continue;
    if ( npc_navmesh ) { npc_navmesh->remove_all( pos_cmp ); }
    if ( ghost_navmesh ) { ghost_navmesh->remove_all( pos_cmp ); }
    if ( player_navmesh ) { player_navmesh->insert( segment_entt, pos_cmp ); }
  }
}

} // namespace Game::Sys
