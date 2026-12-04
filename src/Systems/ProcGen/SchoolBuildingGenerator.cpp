#include <Components/Persistent/PlayerStartPosition.hpp>
#include <Components/Persistent/SchoolCorridorExtraLinks.hpp>
#include <Components/Persistent/SchoolCorridorWidth.hpp>
#include <Components/Persistent/SchoolRoomClearance.hpp>
#include <Components/Persistent/SchoolRoomMaxArea.hpp>
#include <Components/Persistent/SchoolRoomMaxCount.hpp>
#include <Components/Persistent/SchoolRoomMinArea.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/Wall.hpp>
#include <Components/WorldTile.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/ProcGen/SchoolBuildingGenerator.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <optional>

namespace Game::Sys::ProcGen
{

namespace
{

//! @brief Manhattan distance between two cells.
int manhattan( sf::Vector2i a, sf::Vector2i b ) { return std::abs( a.x - b.x ) + std::abs( a.y - b.y ); }

//! @brief Centre cell of a room's interior.
sf::Vector2i interior_centre( const sf::IntRect &outline ) { return outline.position + outline.size / 2; }

//! @brief A spawn room side a corridor leaves from.
enum class Exit : int { NORTH, EAST, SOUTH };

} // namespace

void SchoolBuildingGenerator::init( const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &item_sm,
                                    const PathFinding::SpatialHashGridSharedPtr &world_tile_sm )
{
  m_reserved_sm = reserved_sm;
  m_item_sm = item_sm;
  m_world_tile_sm = world_tile_sm;
}

void SchoolBuildingGenerator::generate( sf::Vector2u map_grid_size, const sf::IntRect &spawn_cells )
{
  m_map_size = sf::Vector2i( map_grid_size );
  m_mask.assign( static_cast<std::size_t>( m_map_size.x ) * static_cast<std::size_t>( m_map_size.y ), CellKind::EMPTY );
  m_rooms.clear();
  m_clearance = Sys::PersistSystem::get<Cmp::Persist::SchoolRoomClearance>( reg() ).get_value();
  m_corridor_width = Sys::PersistSystem::get<Cmp::Persist::SchoolCorridorWidth>( reg() ).get_value();

  // 1. rooms: the spawn area is the first room, then the random ones
  m_rooms.push_back( sf::IntRect{ spawn_cells.position - sf::Vector2i{ 1, 1 }, spawn_cells.size + sf::Vector2i{ 2, 2 } } );
  for ( int cy = spawn_cells.position.y; cy < spawn_cells.position.y + spawn_cells.size.y; ++cy )
  {
    for ( int cx = spawn_cells.position.x; cx < spawn_cells.position.x + spawn_cells.size.x; ++cx )
    {
      if ( in_bounds( { cx, cy } ) ) set_cell( { cx, cy }, CellKind::FLOOR );
    }
  }
  const sf::Vector2f start_px = Sys::PersistSystem::get<Cmp::Persist::PlayerStartPosition>( reg() );
  place_rooms( Utils::Grid::px_to_cell( start_px ) );

  // 2. corridors
  connect_spawn_room();
  connect_rooms();

  // 3. walls and caps around every room and corridor
  build_walls();

  SPDLOG_INFO( "Generated school building: {} rooms (plus the spawn room)", m_rooms.size() - 1 );
}

void SchoolBuildingGenerator::place_rooms( sf::Vector2i start_cell )
{
  const int max_count = Sys::PersistSystem::get<Cmp::Persist::SchoolRoomMaxCount>( reg() ).get_value();
  const int min_area = Sys::PersistSystem::get<Cmp::Persist::SchoolRoomMinArea>( reg() ).get_value();
  const int max_area = Sys::PersistSystem::get<Cmp::Persist::SchoolRoomMaxArea>( reg() ).get_value();
  const int map_w = m_map_size.x;
  const int map_h = m_map_size.y;

  int attempts = 0;
  while ( static_cast<int>( m_rooms.size() ) - 1 < max_count )
  {
    if ( attempts++ >= kMaxAttempts )
    {
      SPDLOG_WARN( "Max attempts reached when generating school rooms, placed {}/{}.", m_rooms.size() - 1, max_count );
      break;
    }

    // interior size: min_area <= iw * ih <= max_area
    const int iw = Cmp::RandomInt{ kMinInteriorSide, std::max( kMinInteriorSide, max_area / kMinInteriorSide ) }.gen();
    const int ih_min = std::max( kMinInteriorSide, ( min_area + iw - 1 ) / iw );
    const int ih_max = max_area / iw;
    if ( ih_min > ih_max ) continue;
    const int ih = Cmp::RandomInt{ ih_min, ih_max }.gen();
    if ( std::max( iw, ih ) > kMaxInteriorSideRatio * std::min( iw, ih ) ) continue;

    // outline = interior + one-cell wall ring; keep a wall column/row and the top cap row off the map edge
    if ( iw + 4 > map_w or ih + 5 > map_h ) continue;
    const sf::Vector2i origin{ Cmp::RandomInt{ 1, map_w - ( iw + 3 ) }.gen(), Cmp::RandomInt{ 2, map_h - ( ih + 3 ) }.gen() };

    // try the rolled size, then progressively smaller ones (one cell off the longer side first) down to the minimum
    // area, before abandoning this position
    sf::Vector2i interior{ iw, ih };
    auto outline_of = [&]( sf::Vector2i in ) { return sf::IntRect{ origin, in + sf::Vector2i{ 2, 2 } }; };
    bool fits = can_place( footprint_cells( outline_of( interior ) ), start_cell );
    while ( not fits )
    {
      const sf::Vector2i shrink_w{ interior.x - 1, interior.y };
      const sf::Vector2i shrink_h{ interior.x, interior.y - 1 };
      const std::array<sf::Vector2i, 2> candidates = interior.x >= interior.y ? std::array{ shrink_w, shrink_h } : std::array{ shrink_h, shrink_w };
      const auto *const next = std::ranges::find_if( candidates, [&]( sf::Vector2i c ) { return is_allowed_interior( c, min_area ); } );
      if ( next == candidates.end() ) break;
      interior = *next;
      fits = can_place( footprint_cells( outline_of( interior ) ), start_cell );
    }
    if ( not fits ) continue;

    const sf::IntRect outline = outline_of( interior );
    SPDLOG_DEBUG( "School room at ({}, {}) interior {}x{} ({} cells, rolled {}x{})", origin.x, origin.y, interior.x, interior.y,
                  interior.x * interior.y, iw, ih );
    m_rooms.push_back( outline );
    carve( sf::IntRect{ outline.position + sf::Vector2i{ 1, 1 }, interior } );
  }
}

void SchoolBuildingGenerator::connect_spawn_room()
{
  if ( m_rooms.size() < 2 )
  {
    SPDLOG_WARN( "No school rooms to connect the spawn room to" );
    return;
  }

  const sf::IntRect &spawn = m_rooms.front();
  const int left = spawn.position.x + 1;
  const int top = spawn.position.y + 1;
  const int right = spawn.position.x + spawn.size.x - 2;
  const int bottom = spawn.position.y + spawn.size.y - 2;
  const int w = m_corridor_width;
  // the stub runs past the spawn room's clearance, so it ends beyond any room's wall
  const int stub = m_clearance + 1;
  const int mid_x = left + std::max( 0, ( right - left + 1 - w ) / 2 );
  const int mid_y = top + std::max( 0, ( bottom - top + 1 - w ) / 2 );

  for ( const Exit exit : std::array{ Exit::NORTH, Exit::EAST, Exit::SOUTH } )
  {
    // the straight stub out of the side, and the corridor anchor at its far end
    sf::IntRect stub_cells;
    sf::Vector2i stub_end;
    switch ( exit )
    {
      case Exit::NORTH:
        stub_cells = { { mid_x, top - stub }, { w, stub } };
        stub_end = { mid_x, top - stub };
        break;
      case Exit::EAST:
        stub_cells = { { right + 1, mid_y }, { stub, w } };
        stub_end = { right + stub - w + 1, mid_y };
        break;
      case Exit::SOUTH:
        stub_cells = { { mid_x, bottom + 1 }, { w, stub } };
        stub_end = { mid_x, bottom + stub - w + 1 };
        break;
    }
    carve( stub_cells );

    // nearest room whose centre lies beyond the stub in the exit direction; else the nearest room overall
    auto beyond = [&]( sf::Vector2i c )
    {
      switch ( exit )
      {
        case Exit::NORTH: return c.y < stub_end.y;
        case Exit::EAST: return c.x > stub_end.x + w - 1;
        case Exit::SOUTH: return c.y > stub_end.y + w - 1;
      }
      return false;
    };
    std::optional<std::size_t> best;
    std::optional<std::size_t> best_any;
    for ( std::size_t i = 1; i < m_rooms.size(); ++i )
    {
      const sf::Vector2i anchor = corridor_anchor( m_rooms.at( i ) );
      const int d = manhattan( stub_end, anchor );
      if ( not best_any or d < manhattan( stub_end, corridor_anchor( m_rooms.at( *best_any ) ) ) ) best_any = i;
      if ( beyond( anchor ) and ( not best or d < manhattan( stub_end, corridor_anchor( m_rooms.at( *best ) ) ) ) ) best = i;
    }
    if ( not best )
    {
      SPDLOG_WARN( "No school room beyond spawn exit {}, linking the nearest room instead", static_cast<int>( exit ) );
      best = best_any;
    }

    // leave along the exit axis first, so the corridor never doubles back into the spawn room
    carve_corridor( stub_end, corridor_anchor( m_rooms.at( *best ) ), exit == Exit::EAST );
  }
}

void SchoolBuildingGenerator::connect_rooms()
{
  // the random rooms only; the spawn room (index 0) is linked by connect_spawn_room()
  const std::size_t first = 1;
  const std::size_t count = m_rooms.size();
  if ( count <= first + 1 ) return;

  std::vector<sf::Vector2i> anchors;
  anchors.reserve( count );
  for ( const auto &room : m_rooms )
  {
    anchors.push_back( corridor_anchor( room ) );
  }

  // Prim's minimum spanning tree over the room centres
  std::vector<std::pair<std::size_t, std::size_t>> links;
  std::vector<bool> in_tree( count, false );
  std::vector<int> best_dist( count, std::numeric_limits<int>::max() );
  std::vector<std::size_t> best_from( count, first );
  best_dist.at( first ) = 0;
  for ( std::size_t step = first; step < count; ++step )
  {
    std::size_t next = count;
    for ( std::size_t i = first; i < count; ++i )
    {
      if ( not in_tree.at( i ) and ( next == count or best_dist.at( i ) < best_dist.at( next ) ) ) next = i;
    }
    in_tree.at( next ) = true;
    if ( next != first ) links.emplace_back( best_from.at( next ), next );
    for ( std::size_t i = first; i < count; ++i )
    {
      const int d = manhattan( anchors.at( next ), anchors.at( i ) );
      if ( not in_tree.at( i ) and d < best_dist.at( i ) )
      {
        best_dist.at( i ) = d;
        best_from.at( i ) = next;
      }
    }
  }

  auto is_linked = [&]( std::size_t a, std::size_t b )
  { return std::ranges::any_of( links, [&]( const auto &l ) { return ( l.first == a and l.second == b ) or ( l.first == b and l.second == a ); } ); };

  // loops: each room's nearest room it isn't linked to yet, shortest first
  const int extra_pct = Sys::PersistSystem::get<Cmp::Persist::SchoolCorridorExtraLinks>( reg() ).get_value();
  const auto extra_count = static_cast<std::size_t>( std::lround( static_cast<double>( ( count - first ) * extra_pct ) / 100.0 ) );
  std::vector<std::pair<std::size_t, std::size_t>> candidates;
  for ( std::size_t i = first; i < count; ++i )
  {
    std::optional<std::size_t> nearest;
    for ( std::size_t j = first; j < count; ++j )
    {
      if ( i == j or is_linked( i, j ) ) continue;
      if ( not nearest or manhattan( anchors.at( i ), anchors.at( j ) ) < manhattan( anchors.at( i ), anchors.at( *nearest ) ) ) nearest = j;
    }
    if ( not nearest ) continue;
    const std::pair<std::size_t, std::size_t> link{ std::min( i, *nearest ), std::max( i, *nearest ) };
    if ( std::ranges::find( candidates, link ) == candidates.end() ) candidates.push_back( link );
  }
  std::ranges::sort( candidates, {}, [&]( const auto &l ) { return manhattan( anchors.at( l.first ), anchors.at( l.second ) ); } );
  const std::size_t extras = std::min( extra_count, candidates.size() );
  links.insert( links.end(), candidates.begin(), candidates.begin() + static_cast<std::ptrdiff_t>( extras ) );

  for ( const auto &[a, b] : links )
  {
    carve_corridor( anchors.at( a ), anchors.at( b ), Cmp::RandomInt{ 0, 1 }.gen() == 0 );
  }
  SPDLOG_DEBUG( "School corridors: {} tree links, {} extra links", count - first - 1, extras );
}

void SchoolBuildingGenerator::build_walls()
{
  constexpr std::array<sf::Vector2i, 8> kNeighbours{ sf::Vector2i{ -1, -1 }, sf::Vector2i{ 0, -1 }, sf::Vector2i{ 1, -1 }, sf::Vector2i{ -1, 0 },
                                                    sf::Vector2i{ 1, 0 },   sf::Vector2i{ -1, 1 }, sf::Vector2i{ 0, 1 },  sf::Vector2i{ 1, 1 } };

  // mark first, so the wall entities created below don't affect which cells become walls
  for ( int cy = 0; cy < m_map_size.y; ++cy )
  {
    for ( int cx = 0; cx < m_map_size.x; ++cx )
    {
      const sf::Vector2i cell{ cx, cy };
      if ( get_cell( cell ) != CellKind::EMPTY ) continue;
      const bool borders_floor = std::ranges::any_of( kNeighbours, [&]( sf::Vector2i d )
                                                      { return in_bounds( cell + d ) and get_cell( cell + d ) == CellKind::FLOOR; } );
      // the boundary wall already closes off this side (e.g. the spawn room's west side)
      if ( borders_floor and not is_wall_within( sf::IntRect{ cell, { 1, 1 } } ) ) set_cell( cell, CellKind::WALL );
    }
  }

  const Sprites::SpriteSheet &ss_main = Sys::SpriteStore::instance().get( "sprite.school.building.wall.main" );
  const Sprites::SpriteSheet &ss_cap = Sys::SpriteStore::instance().get( "sprite.school.building.wall.cap" );
  const auto reserved_sm = m_reserved_sm.lock();
  int wall_count = 0;
  for ( int cy = 0; cy < m_map_size.y; ++cy )
  {
    for ( int cx = 0; cx < m_map_size.x; ++cx )
    {
      const sf::Vector2i cell{ cx, cy };
      if ( get_cell( cell ) != CellKind::WALL ) continue;
      Factory::Obstacle::add_building_wall( reg(), reserved_sm.get(), world_tile_at( cell ), ss_main, ss_cap );
      ++wall_count;
    }
  }
  SPDLOG_DEBUG( "School building: {} wall cells", wall_count );
}

sf::IntRect SchoolBuildingGenerator::footprint_cells( const sf::IntRect &outline )
{
  return { { outline.position.x, outline.position.y - 1 }, { outline.size.x, outline.size.y + 1 } };
}

bool SchoolBuildingGenerator::is_allowed_interior( sf::Vector2i interior, int min_area )
{
  return interior.x >= kMinInteriorSide and interior.y >= kMinInteriorSide and interior.x * interior.y >= min_area and
         std::max( interior.x, interior.y ) <= kMaxInteriorSideRatio * std::min( interior.x, interior.y );
}

bool SchoolBuildingGenerator::can_place( const sf::IntRect &footprint, sf::Vector2i start_cell ) const
{
  const sf::IntRect spaced{ footprint.position - sf::Vector2i{ m_clearance, m_clearance },
                            footprint.size + sf::Vector2i{ 2 * m_clearance, 2 * m_clearance } };
  if ( spaced.contains( start_cell ) ) return false;
  for ( const auto &room : m_rooms )
  {
    if ( spaced.findIntersection( footprint_cells( room ) ).has_value() ) return false;
  }
  if ( is_wall_within( spaced ) ) return false;
  return not is_area_blocked( footprint );
}

bool SchoolBuildingGenerator::is_wall_within( const sf::IntRect &cells ) const
{
  const auto reserved_sm = m_reserved_sm.lock();
  if ( not reserved_sm ) return false;
  for ( int cy = cells.position.y; cy < cells.position.y + cells.size.y; ++cy )
  {
    for ( int cx = cells.position.x; cx < cells.position.x + cells.size.x; ++cx )
    {
      const Cmp::Position pos( Utils::Grid::cell_to_px( { cx, cy } ), Constants::kGridSizePxF );
      for ( auto e : reserved_sm->at( pos ) )
      {
        if ( reg().valid( e ) and reg().all_of<Cmp::Wall>( e ) ) return true;
      }
    }
  }
  return false;
}

bool SchoolBuildingGenerator::is_area_blocked( const sf::IntRect &cells ) const
{
  const auto reserved_sm = m_reserved_sm.lock();
  const auto item_sm = m_item_sm.lock();
  for ( int cy = cells.position.y; cy < cells.position.y + cells.size.y; ++cy )
  {
    for ( int cx = cells.position.x; cx < cells.position.x + cells.size.x; ++cx )
    {
      const Cmp::Position pos( Utils::Grid::cell_to_px( { cx, cy } ), Constants::kGridSizePxF );
      if ( reserved_sm and not reserved_sm->at( pos ).empty() ) return true;
      if ( item_sm and not item_sm->at( pos ).empty() ) return true;
    }
  }
  return false;
}

sf::Vector2i SchoolBuildingGenerator::corridor_anchor( const sf::IntRect &outline ) const
{
  const int half = ( m_corridor_width - 1 ) / 2;
  return interior_centre( outline ) - sf::Vector2i{ half, half };
}

void SchoolBuildingGenerator::carve_corridor( sf::Vector2i from, sf::Vector2i to, bool horizontal_first )
{
  const int w = m_corridor_width;
  // the corner cell is where the first leg ends and the second begins
  const sf::Vector2i corner = horizontal_first ? sf::Vector2i{ to.x, from.y } : sf::Vector2i{ from.x, to.y };
  auto leg = [&]( sf::Vector2i a, sf::Vector2i b )
  {
    const sf::Vector2i lo{ std::min( a.x, b.x ), std::min( a.y, b.y ) };
    const sf::Vector2i hi{ std::max( a.x, b.x ), std::max( a.y, b.y ) };
    carve( sf::IntRect{ lo, hi - lo + sf::Vector2i{ w, w } } );
  };
  leg( from, corner );
  leg( corner, to );
}

void SchoolBuildingGenerator::carve( const sf::IntRect &cells )
{
  // floor stays two cells off the left/right/bottom edge and three off the top: room for the boundary, a wall and
  // (at the top) the wall's cap
  const int min_x = 2;
  const int max_x = m_map_size.x - 3;
  const int min_y = 3;
  const int max_y = m_map_size.y - 3;
  for ( int cy = std::max( cells.position.y, min_y ); cy <= std::min( cells.position.y + cells.size.y - 1, max_y ); ++cy )
  {
    for ( int cx = std::max( cells.position.x, min_x ); cx <= std::min( cells.position.x + cells.size.x - 1, max_x ); ++cx )
    {
      set_cell( { cx, cy }, CellKind::FLOOR );
    }
  }
}

bool SchoolBuildingGenerator::in_bounds( sf::Vector2i cell ) const
{
  return cell.x >= 0 and cell.y >= 0 and cell.x < m_map_size.x and cell.y < m_map_size.y;
}

SchoolBuildingGenerator::CellKind SchoolBuildingGenerator::get_cell( sf::Vector2i cell ) const
{
  return m_mask.at( static_cast<std::size_t>( cell.y ) * static_cast<std::size_t>( m_map_size.x ) + static_cast<std::size_t>( cell.x ) );
}

void SchoolBuildingGenerator::set_cell( sf::Vector2i cell, CellKind kind )
{
  m_mask.at( static_cast<std::size_t>( cell.y ) * static_cast<std::size_t>( m_map_size.x ) + static_cast<std::size_t>( cell.x ) ) = kind;
}

entt::entity SchoolBuildingGenerator::world_tile_at( sf::Vector2i cell )
{
  const Cmp::Position pos( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF );
  const auto world_tile_sm = m_world_tile_sm.lock();
  if ( world_tile_sm )
  {
    for ( auto e : world_tile_sm->at( pos ) )
    {
      if ( reg().valid( e ) and reg().all_of<Cmp::WorldTile>( e ) ) return e;
    }
  }
  auto entt = Factory::Obstacle::create_world_pos( reg(), pos.position );
  if ( world_tile_sm ) world_tile_sm->insert( entt, pos );
  return entt;
}

} // namespace Game::Sys::ProcGen
