#include <Components/AbsoluteOffset.hpp>
#include <Components/AbsoluteRotation.hpp>
#include <Components/AnimData.hpp>
#include <Components/LerpPosition.hpp>
#include <Components/Npc/Drknox.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Npc/NpcFootstep.hpp>
#include <Components/Persistent/VillageSignpostGridDivisions.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/Village/Building.hpp>
#include <Components/Village/Path.hpp>
#include <Components/Village/Signpost.hpp>
#include <Components/Village/SignpostPanel.hpp>
#include <Components/Village/UniversityEntrance.hpp>
#include <Components/ZOrderValue.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Systems/VillageSignpostSystem.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Maths.hpp>
#include <Utils/Player.hpp>

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>

namespace Game::Sys
{

void VillageSignpostSystem::init( const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &ghost_navmesh,
                                  const PathFinding::SpatialHashGridSharedPtr &player_navmesh, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
                                  const PathFinding::SpatialHashGridSharedPtr &item_sm )
{
  m_npc_navmesh = npc_navmesh;
  m_ghost_navmesh = ghost_navmesh;
  m_player_navmesh = player_navmesh;
  m_reserved_sm = reserved_sm;
  m_item_sm = item_sm;
}

void VillageSignpostSystem::plan( sf::Vector2u map_grid_size )
{
  m_planned.clear();
  m_target_px.reset();

  // the signposts first point to the university; no university, nothing to point to
  if ( reg().view<Cmp::Village::UniversityEntrance>().empty() ) return;

  const auto reserved_sm = m_reserved_sm.lock();
  const auto player_navmesh = m_player_navmesh.lock();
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

  // free ground beside a path: never on the path itself, a wall or other obstacle, or within a building (e.g. a doorway)
  auto is_candidate = [&]( sf::Vector2i cell )
  {
    if ( not map_cells.contains( cell ) or is_path( cell ) ) return false;
    static constexpr std::array<sf::Vector2i, 4> kCardinals{ sf::Vector2i{ 1, 0 }, sf::Vector2i{ -1, 0 }, sf::Vector2i{ 0, 1 }, sf::Vector2i{ 0, -1 } };
    if ( std::ranges::none_of( kCardinals, [&]( sf::Vector2i offset ) { return is_path( cell + offset ); } ) ) return false;
    const Cmp::Position pos( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF );
    if ( reserved_sm and not reserved_sm->at( pos ).empty() ) return false;
    if ( player_navmesh and not player_navmesh->at( pos ).empty() ) return false;
    for ( const auto &[building_entt, building_cmp] : reg().view<Cmp::Village::Building>().each() )
    {
      if ( building_cmp.footprint_cells().contains( cell ) ) return false;
    }
    return true;
  };

  // the map divided into divisions x divisions sections, whatever its size
  const int divisions = Sys::PersistSystem::get<Cmp::Persist::VillageSignpostGridDivisions>( reg() ).get_value();
  std::vector<std::vector<sf::Vector2i>> sections( static_cast<std::size_t>( divisions * divisions ) );
  for ( int cy = 0; cy < map_h; ++cy )
  {
    for ( int cx = 0; cx < map_w; ++cx )
    {
      const sf::Vector2i cell{ cx, cy };
      if ( not is_candidate( cell ) ) continue;
      const int section_x = cx * divisions / map_w;
      const int section_y = cy * divisions / map_h;
      sections.at( static_cast<std::size_t>( section_y * divisions + section_x ) ).push_back( cell );
    }
  }

  // one signpost per section, on a random candidate
  for ( const auto &candidates : sections )
  {
    if ( candidates.empty() ) continue;
    const sf::Vector2i cell = candidates.at( static_cast<std::size_t>( Cmp::RandomInt{ 0, static_cast<int>( candidates.size() ) - 1 }.gen() ) );
    m_planned.push_back( Utils::Grid::cell_to_px( cell ) );
  }
  SPDLOG_INFO( "Planned {} village signposts in {}x{} sections", m_planned.size(), divisions, divisions );
}

void VillageSignpostSystem::update()
{
  // the university only opens once Dr Knox has despawned inside it: tells "gone" from "never spawned"
  if ( not m_target_px and university_open() )
  {
    for ( const auto &[university_entt, building_cmp, entrance_cmp] : reg().view<Cmp::Village::Building, Cmp::Village::UniversityEntrance>().each() )
    {
      set_target_px( building_cmp.m_doorways.at( entrance_cmp.get_doorway_index() ) + Constants::kGridSizePxF / 2.f );
    }
  }
  if ( m_planned.empty() or not m_target_px or not knox_gone() ) return;

  // all at once; any whose cell is occupied right now wait for it to clear, any built over since plan() are dropped
  const auto done = std::ranges::remove_if( m_planned,
                                            [this]( sf::Vector2f pos_px )
                                            {
                                              if ( is_cell_reserved( pos_px ) ) return true;
                                              if ( not is_cell_free( pos_px ) ) return false;
                                              place( pos_px );
                                              return true;
                                            } );
  m_planned.erase( done.begin(), done.end() );
}

void VillageSignpostSystem::set_target_px( sf::Vector2f target_px )
{
  m_target_px = target_px;
  // the planned ones pick their angle when placed
  for ( const auto &[panel_entt, pos_cmp] : reg().view<Cmp::Village::SignpostPanel, Cmp::Position>().each() )
  {
    reg().emplace_or_replace<Cmp::AbsoluteRotation>( panel_entt, panel_angle( pos_cmp.position ) );
  }
}

bool VillageSignpostSystem::university_open()
{
  for ( const auto &[university_entt, entrance_cmp] : reg().view<Cmp::Village::UniversityEntrance>().each() )
  {
    if ( entrance_cmp.is_open() ) return true;
  }
  return false;
}

bool VillageSignpostSystem::knox_gone()
{
  return reg().view<Cmp::Npc::Drknox>().empty() and reg().view<Cmp::Npc::NpcFootstep>().empty();
}

float VillageSignpostSystem::panel_angle( sf::Vector2f pos_px ) const
{
  if ( not m_target_px ) return 0.f;
  const auto angle = Utils::Maths::angle( *m_target_px - ( pos_px + Constants::kGridSizePxF / 2.f ) );
  return angle.value_or( sf::Angle::Zero ).asDegrees();
}

bool VillageSignpostSystem::is_cell_reserved( sf::Vector2f pos_px )
{
  const auto reserved_sm = m_reserved_sm.lock();
  return reserved_sm and not reserved_sm->at( Cmp::Position( pos_px, Constants::kGridSizePxF ) ).empty();
}

bool VillageSignpostSystem::is_cell_free( sf::Vector2f pos_px )
{
  const Cmp::Position cell_pos( pos_px, Constants::kGridSizePxF );
  if ( Utils::Player::get_position( reg() ).findIntersection( cell_pos ) ) return false;
  for ( const auto &[npc_entt, npc_cmp, npc_pos_cmp] : reg().view<Cmp::Npc::NPC, Cmp::Position>().each() )
  {
    if ( npc_pos_cmp.findIntersection( cell_pos ) ) return false;
    // or stepping onto it
    if ( const auto *lerp_cmp = reg().try_get<Cmp::LerpPosition>( npc_entt );
         lerp_cmp and sf::FloatRect( lerp_cmp->m_target, npc_pos_cmp.size ).findIntersection( cell_pos ) )
    {
      return false;
    }
  }
  const auto item_sm = m_item_sm.lock();
  return not item_sm or item_sm->at( cell_pos ).empty();
}

void VillageSignpostSystem::place( sf::Vector2f pos_px )
{
  const Sprites::SpriteSheet &ss = Sys::SpriteStore::instance().get( "sprite.village.university.sign.post" );
  const Cmp::Position pos_cmp( pos_px, Constants::kGridSizePxF );
  const auto signpost_entt = reg().create();
  reg().emplace<Cmp::Position>( signpost_entt, pos_cmp );
  reg().emplace<Cmp::Village::Signpost>( signpost_entt );
  // a blocking obstacle, like the university sign; plan() already checked the cell is free in the reserved grid
  Factory::Obstacle::add_obstacle( reg(), signpost_entt );
  Factory::Obstacle::decorate_obstacle( reg(), signpost_entt, pos_cmp, ss, 0, ss.zorder( 0, pos_cmp.y() ) );

  // the navmeshes were built at scene init: keep them in step, as create_*_navmesh() would have
  if ( auto npc_navmesh = m_npc_navmesh.lock() ) { npc_navmesh->remove_all( pos_cmp ); }
  if ( auto ghost_navmesh = m_ghost_navmesh.lock() ) { ghost_navmesh->remove_all( pos_cmp ); }
  if ( auto player_navmesh = m_player_navmesh.lock() ) { player_navmesh->insert( signpost_entt, pos_cmp ); }
  if ( auto reserved_sm = m_reserved_sm.lock() ) { reserved_sm->insert( signpost_entt, pos_cmp ); }

  // the panel: decoration only, rotated about the cell centre toward the target; its offset on the post is baked into
  // its sprite
  const Sprites::SpriteSheet &ss_panel = Sys::SpriteStore::instance().get( "sprite.village.university.sign.panel" );
  const auto panel_entt = reg().create();
  reg().emplace<Cmp::Position>( panel_entt, pos_cmp );
  reg().emplace<Cmp::Village::SignpostPanel>( panel_entt );
  reg().emplace<Cmp::ZOrderValue>( panel_entt, ss_panel.zorder( 0, pos_cmp.y() ) );
  reg().emplace<Cmp::AbsoluteOffset>( panel_entt, pos_cmp.size / 2.f );
  reg().emplace<Cmp::AbsoluteRotation>( panel_entt, panel_angle( pos_px ) );
  // clang-format off
  reg().emplace<Cmp::AnimData>( panel_entt, Cmp::AnimData::Config{
        .sprite_type = ss_panel.type(),
        .frame_index_offset = 0,
        .enabled = true
  });
  // clang-format on
}

} // namespace Game::Sys
