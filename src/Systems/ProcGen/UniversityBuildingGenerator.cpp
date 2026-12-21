#include <Components/Persistent/UniversityAntechamberClearance.hpp>
#include <Components/Persistent/UniversityAntechamberMaxArea.hpp>
#include <Components/Persistent/UniversityAntechamberMaxCount.hpp>
#include <Components/Persistent/UniversityAntechamberMinArea.hpp>
#include <Components/Persistent/UniversityCorridorExtraLinks.hpp>
#include <Components/Persistent/UniversityCorridorWidth.hpp>
#include <Components/Persistent/UniversityLeverRoomCount.hpp>
#include <Components/Persistent/UniversityRoomMaxArea.hpp>
#include <Components/Persistent/UniversityRoomMaxDoorways.hpp>
#include <Components/Persistent/UniversityRoomMinArea.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/SceneSettings/PlayerStartPosition.hpp>
#include <Components/University/Chest.hpp>
#include <Components/University/Door.hpp>
#include <Components/University/Lever.hpp>
#include <Components/University/LeverPath.hpp>
#include <Components/University/RoomLayout.hpp>
#include <Components/University/Wall.hpp>
#include <Components/Wall.hpp>
#include <Components/WorldTile.hpp>
#include <Components/ZOrderValue.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/ProcGen/UniversityBuildingGenerator.hpp>
#include <Systems/ProcGen/UniversityLeverRouter.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Utils.hpp>

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
#include <queue>
#include <utility>

namespace Game::Sys::ProcGen
{

namespace
{

//! @brief Manhattan distance between two cells.
int manhattan( sf::Vector2i a, sf::Vector2i b ) { return std::abs( a.x - b.x ) + std::abs( a.y - b.y ); }

//! @brief The four orthogonal neighbour offsets.
constexpr std::array<sf::Vector2i, 4> kNeighbours4{ sf::Vector2i{ 0, -1 }, sf::Vector2i{ 1, 0 }, sf::Vector2i{ 0, 1 }, sf::Vector2i{ -1, 0 } };

//! @brief The eight neighbour offsets, orthogonal and diagonal.
constexpr std::array<sf::Vector2i, 8> kNeighbours8{ sf::Vector2i{ -1, -1 }, sf::Vector2i{ 0, -1 }, sf::Vector2i{ 1, -1 }, sf::Vector2i{ -1, 0 },
                                                    sf::Vector2i{ 1, 0 },   sf::Vector2i{ -1, 1 }, sf::Vector2i{ 0, 1 },  sf::Vector2i{ 1, 1 } };

//! @brief Centre cell of an antechamber's interior.
sf::Vector2i interior_centre( const sf::IntRect &outline ) { return outline.position + outline.size / 2; }

//! @brief The unit step out of each spawn antechamber side a corridor leaves from: north, east and south.
constexpr std::array<sf::Vector2i, 3> kSpawnExits{ sf::Vector2i{ 0, -1 }, sf::Vector2i{ 1, 0 }, sf::Vector2i{ 0, 1 } };

//! @brief The `length` cells deep strip running alongside `cells`, on its `dir` side.
sf::IntRect beyond_rect( const sf::IntRect &cells, sf::Vector2i dir, int length )
{
  if ( dir.x < 0 ) return { { cells.position.x - length, cells.position.y }, { length, cells.size.y } };
  if ( dir.x > 0 ) return { { cells.position.x + cells.size.x, cells.position.y }, { length, cells.size.y } };
  if ( dir.y < 0 ) return { { cells.position.x, cells.position.y - length }, { cells.size.x, length } };
  return { { cells.position.x, cells.position.y + cells.size.y }, { cells.size.x, length } };
}

} // namespace

void UniversityBuildingGenerator::init( const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
                                        const PathFinding::SpatialHashGridSharedPtr &item_sm,
                                        const PathFinding::SpatialHashGridSharedPtr &world_tile_sm )
{
  m_reserved_sm = reserved_sm;
  m_item_sm = item_sm;
  m_world_tile_sm = world_tile_sm;
}

void UniversityBuildingGenerator::generate( sf::Vector2u map_grid_size, const sf::IntRect &spawn_cells,
                                            const std::vector<sf::Vector2i> &reserved_cells )
{
  m_map_size = sf::Vector2i( map_grid_size );
  m_mask.assign( static_cast<std::size_t>( m_map_size.x ) * static_cast<std::size_t>( m_map_size.y ), CellKind::EMPTY );
  m_antechambers.clear();
  m_clearance = Sys::PersistSystem::get<Cmp::Persist::UniversityAntechamberClearance>( reg() ).get_value();
  m_corridor_width = Sys::PersistSystem::get<Cmp::Persist::UniversityCorridorWidth>( reg() ).get_value();

  // 0. the scene's own structures: its walls, and the authored rooms everything below leaves alone
  mark_scene_walls();
  mark_reserved_rooms( reserved_cells );

  // 1. antechambers: the spawn area is the first one, then the random ones
  m_antechambers.emplace_back( spawn_cells.position - sf::Vector2i{ 1, 1 }, spawn_cells.size + sf::Vector2i{ 2, 2 } );
  for ( int cy = spawn_cells.position.y; cy < spawn_cells.position.y + spawn_cells.size.y; ++cy )
  {
    for ( int cx = spawn_cells.position.x; cx < spawn_cells.position.x + spawn_cells.size.x; ++cx )
    {
      if ( in_bounds( { cx, cy } ) ) set_cell( { cx, cy }, CellKind::FLOOR );
    }
  }
  const sf::Vector2f start_px = Utils::scene_setting<Cmp::SceneSettings::PlayerStartPosition>( reg() ).position;
  place_antechambers( Utils::Grid::px_to_cell( start_px ) );

  // 2. corridors, including one out of each authored room doorway
  connect_spawn_antechamber();
  connect_antechambers();
  connect_reserved_doorways();

  // 3. walls around every antechamber and corridor
  mark_walls();

  // 4. rooms in the space left over
  const std::size_t room_count = carve_rooms();

  // 5. wall and cap entities, including the rooms' partition walls
  build_wall_entities();
  publish_room_layout();
  verify_reserved_reachable();

  // 6. close off the authored rooms until the right lever is pulled
  place_levers_and_doors();

  SPDLOG_INFO( "Generated university building: {} antechambers (plus the spawn antechamber), {} rooms, {} authored rooms", m_antechambers.size() - 1,
               room_count, m_reserved_rooms.size() );
}

void UniversityBuildingGenerator::mark_scene_walls()
{
  // the scene's own walls (the boundary, authored rooms) close off whatever they border, so they never get a building
  // wall, and are never carved through
  for ( int cy = 0; cy < m_map_size.y; ++cy )
  {
    for ( int cx = 0; cx < m_map_size.x; ++cx )
    {
      const sf::Vector2i cell{ cx, cy };
      if ( get_cell( cell ) == CellKind::EMPTY and is_wall_within( sf::IntRect{ cell, { 1, 1 } } ) ) set_cell( cell, CellKind::SCENE_WALL );
    }
  }
}

void UniversityBuildingGenerator::mark_reserved_rooms( const std::vector<sf::Vector2i> &reserved_cells )
{
  m_reserved.assign( m_mask.size(), false );
  m_reserved_rooms.clear();
  m_reserved_room_cells.clear();
  m_reserved_doorways.clear();
  for ( const auto &cell : reserved_cells )
  {
    if ( not in_bounds( cell ) ) continue;
    set_cell( cell, CellKind::RESERVED );
    m_reserved.at( cell_index( cell ) ) = true;
  }

  // 4-connected flood fill from `seed` over the cells `accept` lets through, marking them in `visited`
  auto flood = [&]( sf::Vector2i seed, std::vector<bool> &visited, auto accept )
  {
    std::vector<sf::Vector2i> component;
    std::vector<sf::Vector2i> stack{ seed };
    visited.at( cell_index( seed ) ) = true;
    while ( not stack.empty() )
    {
      const sf::Vector2i cell = stack.back();
      stack.pop_back();
      component.push_back( cell );
      for ( const auto &d : kNeighbours4 )
      {
        const sf::Vector2i next = cell + d;
        if ( not in_bounds( next ) or visited.at( cell_index( next ) ) or not accept( next ) ) continue;
        visited.at( cell_index( next ) ) = true;
        stack.push_back( next );
      }
    }
    return component;
  };

  std::vector<bool> in_room( m_mask.size(), false );
  for ( const auto &seed : reserved_cells )
  {
    if ( not in_bounds( seed ) or in_room.at( cell_index( seed ) ) ) continue;
    auto room = flood( seed, in_room, [&]( sf::Vector2i c ) { return get_cell( c ) == CellKind::RESERVED; } );

    // doorway cells: next to the interior, but neither interior nor wall, i.e. a gap in the wall ring
    std::vector<bool> is_door( m_mask.size(), false );
    std::vector<std::pair<sf::Vector2i, sf::Vector2i>> door_cells;
    for ( const auto &cell : room )
    {
      for ( const auto &d : kNeighbours4 )
      {
        const sf::Vector2i next = cell + d;
        if ( not in_bounds( next ) or is_door.at( cell_index( next ) ) ) continue;
        if ( get_cell( next ) == CellKind::RESERVED or get_cell( next ) == CellKind::SCENE_WALL ) continue;
        is_door.at( cell_index( next ) ) = true;
        m_reserved.at( cell_index( next ) ) = true;
        door_cells.emplace_back( next, d );
      }
    }

    // each run of adjacent doorway cells is one doorway
    std::vector<bool> grouped( m_mask.size(), false );
    std::size_t doorways = 0;
    for ( const auto &[cell, outward] : door_cells )
    {
      if ( grouped.at( cell_index( cell ) ) ) continue;
      const auto door = flood( cell, grouped, [&]( sf::Vector2i c ) { return is_door.at( cell_index( c ) ); } );
      m_reserved_doorways.push_back( ReservedDoorway{ bounding_box( door ), outward } );
      ++doorways;
    }

    const sf::IntRect box = bounding_box( room );
    if ( doorways == 0 )
    {
      SPDLOG_WARN( "University authored room at ({}, {}) has no doorway, it can't be reached", box.position.x, box.position.y );
    }
    SPDLOG_DEBUG( "University authored room at ({}, {}) interior {}x{}, {} doorways", box.position.x, box.position.y, box.size.x, box.size.y,
                  doorways );
    m_reserved_rooms.push_back( sf::IntRect{ box.position - sf::Vector2i{ 1, 1 }, box.size + sf::Vector2i{ 2, 2 } } );
    m_reserved_room_cells.push_back( std::move( room ) );
  }
}

void UniversityBuildingGenerator::place_antechambers( sf::Vector2i start_cell )
{
  const int max_count = Sys::PersistSystem::get<Cmp::Persist::UniversityAntechamberMaxCount>( reg() ).get_value();
  const int min_area = Sys::PersistSystem::get<Cmp::Persist::UniversityAntechamberMinArea>( reg() ).get_value();
  const int max_area = Sys::PersistSystem::get<Cmp::Persist::UniversityAntechamberMaxArea>( reg() ).get_value();
  const int map_w = m_map_size.x;
  const int map_h = m_map_size.y;

  int attempts = 0;
  while ( static_cast<int>( m_antechambers.size() ) - 1 < max_count )
  {
    if ( attempts++ >= kMaxAttempts )
    {
      SPDLOG_WARN( "Max attempts reached when generating university antechambers, placed {}/{}.", m_antechambers.size() - 1, max_count );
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
      const auto next = std::ranges::find_if( candidates, [&]( sf::Vector2i c ) { return is_allowed_interior( c, min_area ); } );
      if ( next == candidates.end() ) break;
      interior = *next;
      fits = can_place( footprint_cells( outline_of( interior ) ), start_cell );
    }
    if ( not fits ) continue;

    const sf::IntRect outline = outline_of( interior );
    SPDLOG_DEBUG( "University antechamber at ({}, {}) interior {}x{} ({} cells, rolled {}x{})", origin.x, origin.y, interior.x, interior.y,
                  interior.x * interior.y, iw, ih );
    m_antechambers.push_back( outline );
    carve( sf::IntRect{ outline.position + sf::Vector2i{ 1, 1 }, interior } );
  }
}

void UniversityBuildingGenerator::connect_spawn_antechamber()
{
  if ( m_antechambers.size() < 2 )
  {
    SPDLOG_WARN( "No university antechambers to connect the spawn antechamber to" );
    return;
  }

  const sf::IntRect &spawn = m_antechambers.front();
  const int left = spawn.position.x + 1;
  const int top = spawn.position.y + 1;
  const int right = spawn.position.x + spawn.size.x - 2;
  const int bottom = spawn.position.y + spawn.size.y - 2;
  const int w = m_corridor_width;
  // the stub runs past the spawn antechamber's clearance, so it ends beyond any antechamber's wall
  const int stub = m_clearance + 1;
  const int mid_x = left + std::max( 0, ( right - left + 1 - w ) / 2 );
  const int mid_y = top + std::max( 0, ( bottom - top + 1 - w ) / 2 );

  for ( const sf::Vector2i exit : kSpawnExits )
  {
    // the straight stub out of the side, and the corridor anchor at its far end
    sf::IntRect stub_cells;
    sf::Vector2i stub_end;
    if ( exit.y < 0 )
    {
      stub_cells = { { mid_x, top - stub }, { w, stub } };
      stub_end = { mid_x, top - stub };
    }
    else if ( exit.x > 0 )
    {
      stub_cells = { { right + 1, mid_y }, { stub, w } };
      stub_end = { right + stub - w + 1, mid_y };
    }
    else
    {
      stub_cells = { { mid_x, bottom + 1 }, { w, stub } };
      stub_end = { mid_x, bottom + stub - w + 1 };
    }
    carve( stub_cells );

    const auto best = nearest_antechamber( stub_end, exit, 1 );
    if ( not best ) continue;
    // leave along the exit axis first, so the corridor never doubles back into the spawn antechamber
    carve_corridor( stub_end, corridor_anchor( m_antechambers.at( *best ) ), exit.x != 0 );
  }
}

std::optional<std::size_t> UniversityBuildingGenerator::nearest_antechamber( sf::Vector2i from, sf::Vector2i dir, std::size_t first ) const
{
  const int w = m_corridor_width;
  // whether an anchor lies past the corridor at `from`, heading `dir`
  auto beyond = [&]( sf::Vector2i c )
  {
    if ( dir.x < 0 ) return c.x < from.x;
    if ( dir.x > 0 ) return c.x > from.x + w - 1;
    if ( dir.y < 0 ) return c.y < from.y;
    return c.y > from.y + w - 1;
  };
  std::optional<std::size_t> best;
  std::optional<std::size_t> best_any;
  for ( std::size_t i = first; i < m_antechambers.size(); ++i )
  {
    const sf::Vector2i anchor = corridor_anchor( m_antechambers.at( i ) );
    const int d = manhattan( from, anchor );
    if ( not best_any or d < manhattan( from, corridor_anchor( m_antechambers.at( *best_any ) ) ) ) best_any = i;
    if ( beyond( anchor ) and ( not best or d < manhattan( from, corridor_anchor( m_antechambers.at( *best ) ) ) ) ) best = i;
  }
  if ( not best )
  {
    SPDLOG_WARN( "No university antechamber beyond ({}, {}) heading ({}, {}), linking the nearest one instead", from.x, from.y, dir.x, dir.y );
    best = best_any;
  }
  return best;
}

void UniversityBuildingGenerator::connect_antechambers()
{
  // the random antechambers only; the spawn antechamber (index 0) is linked by connect_spawn_antechamber()
  const std::size_t first = 1;
  const std::size_t count = m_antechambers.size();
  if ( count <= first + 1 ) return;

  std::vector<sf::Vector2i> anchors;
  anchors.reserve( count );
  for ( const auto &antechamber : m_antechambers )
  {
    anchors.push_back( corridor_anchor( antechamber ) );
  }

  // Prim's minimum spanning tree over the antechamber centres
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

  // loops: each antechamber's nearest one it isn't linked to yet, shortest first
  const int extra_pct = Sys::PersistSystem::get<Cmp::Persist::UniversityCorridorExtraLinks>( reg() ).get_value();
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
  SPDLOG_DEBUG( "University corridors: {} tree links, {} extra links", count - first - 1, extras );
}

void UniversityBuildingGenerator::connect_reserved_doorways()
{
  const int w = m_corridor_width;
  const int stub = m_clearance + 1;
  for ( const auto &door : m_reserved_doorways )
  {
    // the doorway and a straight stub out of it, as wide as the doorway
    carve( door.cells );
    carve( beyond_rect( door.cells, door.outward, stub ) );

    // the corridor anchor: centred across the doorway, at the stub's far end but wholly outside the doorway
    const sf::IntRect &d = door.cells;
    sf::Vector2i anchor;
    if ( door.outward.y != 0 )
    {
      anchor.x = d.position.x + ( ( d.size.x - w ) / 2 );
      anchor.y = door.outward.y < 0 ? std::min( d.position.y - stub, d.position.y - w ) : d.position.y + d.size.y + std::max( 0, stub - w );
    }
    else
    {
      anchor.y = d.position.y + ( ( d.size.y - w ) / 2 );
      anchor.x = door.outward.x < 0 ? std::min( d.position.x - stub, d.position.x - w ) : d.position.x + d.size.x + std::max( 0, stub - w );
    }
    carve( sf::IntRect{ anchor, { w, w } } );

    const auto target = nearest_antechamber( anchor, door.outward, 0 );
    if ( not target )
    {
      SPDLOG_WARN( "No university antechamber to link the authored room doorway at ({}, {}) to", d.position.x, d.position.y );
      continue;
    }
    // leave along the doorway axis first, straight out of the room
    carve_corridor( anchor, corridor_anchor( m_antechambers.at( *target ) ), door.outward.x != 0 );
  }
}

void UniversityBuildingGenerator::mark_walls()
{
  for ( int cy = 0; cy < m_map_size.y; ++cy )
  {
    for ( int cx = 0; cx < m_map_size.x; ++cx )
    {
      const sf::Vector2i cell{ cx, cy };
      if ( get_cell( cell ) != CellKind::EMPTY ) continue;
      const bool borders_floor = std::ranges::any_of( kNeighbours8, [&]( sf::Vector2i d )
      { return in_bounds( cell + d ) and get_cell( cell + d ) == CellKind::FLOOR; } );
      if ( borders_floor ) set_cell( cell, CellKind::WALL );
    }
  }
}

std::size_t UniversityBuildingGenerator::carve_rooms()
{
  const auto min_area = static_cast<std::size_t>( Sys::PersistSystem::get<Cmp::Persist::UniversityRoomMinArea>( reg() ).get_value() );
  const auto max_area = static_cast<std::size_t>( Sys::PersistSystem::get<Cmp::Persist::UniversityRoomMaxArea>( reg() ).get_value() );

  // the antechambers and corridors so far form the network every room must connect to
  m_region.assign( m_mask.size(), kNoRegion );
  for ( std::size_t i = 0; i < m_mask.size(); ++i )
  {
    if ( m_mask.at( i ) == CellKind::FLOOR ) m_region.at( i ) = kNetworkRegion;
  }

  remove_slivers();
  std::vector<sf::Vector2i> all_empty;
  for ( int cy = 0; cy < m_map_size.y; ++cy )
  {
    for ( int cx = 0; cx < m_map_size.x; ++cx )
    {
      if ( get_cell( { cx, cy } ) == CellKind::EMPTY ) all_empty.emplace_back( cx, cy );
    }
  }
  std::vector<std::vector<sf::Vector2i>> pending = empty_components( all_empty );

  // split the leftover space until every piece fits a room, dropping the pieces too small to be one
  std::size_t room_count = 0;
  [[maybe_unused]] int partitions = 0;
  [[maybe_unused]] int dropped = 0;
  while ( not pending.empty() )
  {
    std::vector<sf::Vector2i> cells = std::move( pending.back() );
    pending.pop_back();
    // a later split or sliver pass may have walled some of these in
    std::erase_if( cells, [&]( sf::Vector2i cell ) { return get_cell( cell ) != CellKind::EMPTY; } );
    if ( cells.empty() ) continue;

    if ( cells.size() > max_area and split_region( cells ) )
    {
      ++partitions;
      remove_slivers();
      auto pieces = empty_components( cells );
      pending.insert( pending.end(), std::make_move_iterator( pieces.begin() ), std::make_move_iterator( pieces.end() ) );
      continue;
    }

    const sf::IntRect box = bounding_box( cells );
    if ( cells.size() < min_area or box.size.x < kMinInteriorSide or box.size.y < kMinInteriorSide )
    {
      // walled in, so it reads as solid rather than as a hole in the floor
      for ( const auto &cell : cells )
      {
        set_cell( cell, CellKind::WALL );
      }
      ++dropped;
      continue;
    }

    ++room_count;
    for ( const auto &cell : cells )
    {
      set_cell( cell, CellKind::FLOOR );
      m_region.at( cell_index( cell ) ) = static_cast<int>( room_count );
    }
  }

  const std::size_t sealed = add_doorways( room_count );
  SPDLOG_DEBUG( "University rooms: {} rooms, {} partition walls, {} pieces too small, {} rooms walled in (no doorway)", room_count, partitions,
                dropped, sealed );
  return room_count - sealed;
}

void UniversityBuildingGenerator::remove_slivers()
{
  auto is_empty = [&]( sf::Vector2i cell ) { return in_bounds( cell ) and get_cell( cell ) == CellKind::EMPTY; };
  bool changed = true;
  while ( changed )
  {
    changed = false;
    for ( int cy = 0; cy < m_map_size.y; ++cy )
    {
      for ( int cx = 0; cx < m_map_size.x; ++cx )
      {
        const sf::Vector2i cell{ cx, cy };
        if ( not is_empty( cell ) ) continue;
        // one cell wide, across either axis
        const bool thin_x = not is_empty( cell + sf::Vector2i{ -1, 0 } ) and not is_empty( cell + sf::Vector2i{ 1, 0 } );
        const bool thin_y = not is_empty( cell + sf::Vector2i{ 0, -1 } ) and not is_empty( cell + sf::Vector2i{ 0, 1 } );
        // only touches another empty cell diagonally, through a gap the player could squeeze through
        const bool pinched = std::ranges::any_of(
            std::array{ sf::Vector2i{ -1, -1 }, sf::Vector2i{ 1, -1 }, sf::Vector2i{ -1, 1 }, sf::Vector2i{ 1, 1 } }, [&]( sf::Vector2i d )
        { return is_empty( cell + d ) and not is_empty( cell + sf::Vector2i{ d.x, 0 } ) and not is_empty( cell + sf::Vector2i{ 0, d.y } ); } );
        if ( thin_x or thin_y or pinched )
        {
          set_cell( cell, CellKind::WALL );
          changed = true;
        }
      }
    }
  }
}

std::vector<std::vector<sf::Vector2i>> UniversityBuildingGenerator::empty_components( const std::vector<sf::Vector2i> &seeds ) const
{
  std::vector<std::vector<sf::Vector2i>> components;
  std::vector<bool> visited( m_mask.size(), false );
  std::vector<sf::Vector2i> stack;
  for ( const auto &seed : seeds )
  {
    if ( get_cell( seed ) != CellKind::EMPTY or visited.at( cell_index( seed ) ) ) continue;
    std::vector<sf::Vector2i> component;
    visited.at( cell_index( seed ) ) = true;
    stack.push_back( seed );
    while ( not stack.empty() )
    {
      const sf::Vector2i cell = stack.back();
      stack.pop_back();
      component.push_back( cell );
      for ( const auto &d : kNeighbours4 )
      {
        const sf::Vector2i next = cell + d;
        if ( not in_bounds( next ) or get_cell( next ) != CellKind::EMPTY or visited.at( cell_index( next ) ) ) continue;
        visited.at( cell_index( next ) ) = true;
        stack.push_back( next );
      }
    }
    components.push_back( std::move( component ) );
  }
  return components;
}

bool UniversityBuildingGenerator::split_region( const std::vector<sf::Vector2i> &cells )
{
  const sf::IntRect box = bounding_box( cells );
  // each side of the partition keeps at least a minimum room side
  const int min_span = ( 2 * kMinInteriorSide ) + 1;
  const bool can_split_x = box.size.x >= min_span;
  const bool can_split_y = box.size.y >= min_span;
  if ( not can_split_x and not can_split_y ) return false;

  // a vertical partition across the longer x side, else a horizontal one
  const bool vertical = can_split_x and ( box.size.x >= box.size.y or not can_split_y );
  const int lo = ( vertical ? box.position.x : box.position.y ) + kMinInteriorSide;
  const int hi = ( vertical ? box.position.x + box.size.x : box.position.y + box.size.y ) - 1 - kMinInteriorSide;
  const int line = Cmp::RandomInt{ lo, hi }.gen();

  bool split = false;
  for ( const auto &cell : cells )
  {
    if ( ( vertical ? cell.x : cell.y ) != line ) continue;
    set_cell( cell, CellKind::WALL );
    split = true;
  }
  return split;
}

std::size_t UniversityBuildingGenerator::add_doorways( std::size_t room_count )
{
  const int max_doorways = Sys::PersistSystem::get<Cmp::Persist::UniversityRoomMaxDoorways>( reg() ).get_value();
  auto region_at = [&]( sf::Vector2i cell ) { return in_bounds( cell ) ? m_region.at( cell_index( cell ) ) : kNoRegion; };

  // a wall cell between two different regions, in a straight wall run (not a corner, not next to another doorway)
  struct Doorway
  {
    sf::Vector2i cell;
    int a;
    int b;
  };
  auto still_valid = [&]( const Doorway &door )
  {
    if ( get_cell( door.cell ) != CellKind::WALL ) return false;
    for ( const auto &d : kNeighbours4 )
    {
      const bool across = region_at( door.cell - d ) == door.a and region_at( door.cell + d ) == door.b;
      if ( not across ) continue;
      const sf::Vector2i side{ d.y, d.x };
      return get_cell( door.cell + side ) != CellKind::FLOOR and get_cell( door.cell - side ) != CellKind::FLOOR;
    }
    return false;
  };

  std::vector<Doorway> candidates;
  for ( int cy = 1; cy < m_map_size.y - 1; ++cy )
  {
    for ( int cx = 1; cx < m_map_size.x - 1; ++cx )
    {
      const sf::Vector2i cell{ cx, cy };
      if ( get_cell( cell ) != CellKind::WALL ) continue;
      for ( const auto &d : std::array{ sf::Vector2i{ 1, 0 }, sf::Vector2i{ 0, 1 } } )
      {
        const int a = region_at( cell - d );
        const int b = region_at( cell + d );
        if ( a == kNoRegion or b == kNoRegion or a == b or ( a == kNetworkRegion and b == kNetworkRegion ) ) continue;
        auto doorway_candidate = Doorway{ .cell = cell, .a = a, .b = b };
        if ( still_valid( doorway_candidate ) ) { candidates.push_back( doorway_candidate ); }
      }
    }
  }

  std::vector<bool> connected( room_count + 1, false );
  connected.at( static_cast<std::size_t>( kNetworkRegion ) ) = true;
  std::vector<int> doorway_count( room_count + 1, 0 );
  auto open = [&]( const Doorway &door )
  {
    set_cell( door.cell, CellKind::FLOOR );
    ++doorway_count.at( static_cast<std::size_t>( door.a ) );
    ++doorway_count.at( static_cast<std::size_t>( door.b ) );
  };
  // a random still-valid doorway out of `room` that passes `accept`
  auto pick = [&]( int room, auto accept ) -> std::optional<Doorway>
  {
    std::vector<Doorway> options;
    for ( const auto &door : candidates )
    {
      if ( door.a != room and door.b != room ) continue;
      const int other = door.a == room ? door.b : door.a;
      if ( accept( other ) and still_valid( door ) ) options.push_back( door );
    }
    if ( options.empty() ) return std::nullopt;
    return options.at( static_cast<std::size_t>( Cmp::RandomInt{ 0, static_cast<int>( options.size() ) - 1 }.gen() ) );
  };

  // connect every room: straight into the network if it can, else into a room that is already connected
  bool progress = true;
  while ( progress )
  {
    progress = false;
    for ( int room = 1; room <= static_cast<int>( room_count ); ++room )
    {
      if ( connected.at( static_cast<std::size_t>( room ) ) ) continue;
      auto door = pick( room, []( int other ) { return other == kNetworkRegion; } );
      if ( not door ) door = pick( room, [&]( int other ) { return connected.at( static_cast<std::size_t>( other ) ); } );
      if ( not door ) continue;
      open( *door );
      connected.at( static_cast<std::size_t>( room ) ) = true;
      progress = true;
    }
  }

  // no way in: wall the room in rather than leave it sealed off
  std::size_t sealed = 0;
  for ( std::size_t i = 0; i < m_mask.size(); ++i )
  {
    const int region = m_region.at( i );
    if ( region <= kNetworkRegion or connected.at( static_cast<std::size_t>( region ) ) ) continue;
    m_mask.at( i ) = CellKind::WALL;
    m_region.at( i ) = kNoRegion;
  }
  for ( std::size_t room = 1; room <= room_count; ++room )
  {
    if ( not connected.at( room ) ) ++sealed;
  }

  // extra doorways, up to a random count per room, to any connected neighbour
  for ( int room = 1; room <= static_cast<int>( room_count ); ++room )
  {
    if ( not connected.at( static_cast<std::size_t>( room ) ) ) continue;
    const int wanted = Cmp::RandomInt{ 1, max_doorways }.gen();
    while ( doorway_count.at( static_cast<std::size_t>( room ) ) < wanted )
    {
      const auto door = pick( room, [&]( int other ) { return connected.at( static_cast<std::size_t>( other ) ); } );
      if ( not door ) break;
      open( *door );
    }
  }
  return sealed;
}

void UniversityBuildingGenerator::build_wall_entities()
{
  const Sprites::SpriteSheet &ss_main = Sys::SpriteStore::instance().get( "sprite.university.building.wall.main" );
  const Sprites::SpriteSheet &ss_cap = Sys::SpriteStore::instance().get( "sprite.university.building.wall.cap" );
  const auto reserved_sm = m_reserved_sm.lock();
  [[maybe_unused]] int wall_count = 0;
  for ( int cy = 0; cy < m_map_size.y; ++cy )
  {
    for ( int cx = 0; cx < m_map_size.x; ++cx )
    {
      const sf::Vector2i cell{ cx, cy };
      if ( get_cell( cell ) != CellKind::WALL ) continue;
      const auto [wall_entt, cap_entt] = Factory::Obstacle::add_building_wall( reg(), reserved_sm.get(), world_tile_at( cell ), ss_main, ss_cap );
      // so Watchman searchlights can't see through them, see Utils::Sight
      reg().emplace_or_replace<Cmp::University::Wall>( wall_entt );
      reg().emplace_or_replace<Cmp::University::WallCap>( cap_entt );
      ++wall_count;
    }
  }
  SPDLOG_DEBUG( "University building: {} wall cells", wall_count );
}

void UniversityBuildingGenerator::publish_room_layout()
{
  std::vector<int> rooms( m_mask.size(), Cmp::University::RoomLayout::kNoRoom );
  std::vector<bool> caps( m_mask.size(), false );
  std::vector<bool> scene_walls( m_mask.size(), false );
  int room_count = 0;
  for ( int cy = 0; cy < m_map_size.y; ++cy )
  {
    for ( int cx = 0; cx < m_map_size.x; ++cx )
    {
      const sf::Vector2i cell{ cx, cy };
      const std::size_t idx = cell_index( cell );
      // doorways and rooms walled in by add_doorways() are kNoRegion
      if ( get_cell( cell ) == CellKind::FLOOR and m_region.at( idx ) == kNetworkRegion )
        rooms.at( idx ) = Cmp::University::RoomLayout::kNetwork;
      else if ( get_cell( cell ) == CellKind::FLOOR and m_region.at( idx ) > kNetworkRegion )
        rooms.at( idx ) = m_region.at( idx );
      room_count = std::max( room_count, rooms.at( idx ) );
      // every building wall draws its cap over the cell above it
      const sf::Vector2i below = cell + sf::Vector2i{ 0, 1 };
      caps.at( idx ) = in_bounds( below ) and get_cell( below ) == CellKind::WALL;
      scene_walls.at( idx ) = get_cell( cell ) == CellKind::SCENE_WALL;
    }
  }
  // the authored rooms come after the generated ones
  for ( const auto &room : m_reserved_room_cells )
  {
    ++room_count;
    for ( const auto &cell : room )
    {
      rooms.at( cell_index( cell ) ) = room_count;
    }
  }
  reg().emplace<Cmp::University::RoomLayout>( reg().create(), m_map_size, std::move( rooms ), std::move( caps ), std::move( scene_walls ), m_reserved,
                                              room_count );
}

std::vector<bool> UniversityBuildingGenerator::reachable_from_spawn() const
{
  std::vector<bool> reached( m_mask.size(), false );
  if ( m_antechambers.empty() ) return reached;
  const sf::Vector2i start = interior_centre( m_antechambers.front() );
  if ( not in_bounds( start ) or get_cell( start ) != CellKind::FLOOR ) return reached;
  std::vector<sf::Vector2i> stack{ start };
  reached.at( cell_index( start ) ) = true;
  while ( not stack.empty() )
  {
    const sf::Vector2i cell = stack.back();
    stack.pop_back();
    for ( const auto &d : kNeighbours4 )
    {
      const sf::Vector2i next = cell + d;
      if ( not in_bounds( next ) or reached.at( cell_index( next ) ) or get_cell( next ) != CellKind::FLOOR ) continue;
      reached.at( cell_index( next ) ) = true;
      stack.push_back( next );
    }
  }
  return reached;
}

std::vector<sf::Vector2i> UniversityBuildingGenerator::lever_candidates() const
{
  const std::vector<bool> reached = reachable_from_spawn();
  std::map<int, std::vector<sf::Vector2i>> room_cells;
  for ( int cy = 0; cy < m_map_size.y; ++cy )
  {
    for ( int cx = 0; cx < m_map_size.x; ++cx )
    {
      const sf::Vector2i cell{ cx, cy };
      const int room = m_region.at( cell_index( cell ) );
      if ( room <= kNetworkRegion or not reached.at( cell_index( cell ) ) ) continue;
      const bool clear = std::ranges::all_of( kNeighbours8, [&]( sf::Vector2i d )
      { return in_bounds( cell + d ) and m_region.at( cell_index( cell + d ) ) == room; } );
      // the reserved grid holds the wall caps by now
      if ( clear and not is_area_blocked( sf::IntRect{ cell, { 1, 1 } } ) ) room_cells[room].push_back( cell );
    }
  }

  std::vector<sf::Vector2i> candidates;
  candidates.reserve( room_cells.size() );
  for ( const auto &[room, cells] : room_cells )
  {
    candidates.push_back( cells.at( static_cast<std::size_t>( Cmp::RandomInt{ 0, static_cast<int>( cells.size() ) - 1 }.gen() ) ) );
  }
  // Fisher-Yates shuffle
  for ( std::size_t i = candidates.size(); i > 1; --i )
  {
    std::swap( candidates.at( i - 1 ), candidates.at( static_cast<std::size_t>( Cmp::RandomInt{ 0, static_cast<int>( i ) - 1 }.gen() ) ) );
  }
  return candidates;
}

void UniversityBuildingGenerator::place_levers_and_doors()
{
  if ( m_reserved_doorways.empty() or m_antechambers.empty() ) return;

  const sf::Vector2i spawn_centre = interior_centre( m_antechambers.front() );
  const auto central = std::ranges::min_element( m_reserved_doorways, {},
                                                 [&]( const ReservedDoorway &door ) { return manhattan( spawn_centre, door.cells.position ); } );

  UniversityLeverRouter::Map map{ .size = m_map_size,
                                  .floor = std::vector<bool>( m_mask.size() ),
                                  .capped = std::vector<bool>( m_mask.size() ),
                                  .door = central->cells,
                                  .outward = central->outward };
  for ( int cy = 0; cy < m_map_size.y; ++cy )
  {
    for ( int cx = 0; cx < m_map_size.x; ++cx )
    {
      const sf::Vector2i cell{ cx, cy };
      map.floor.at( cell_index( cell ) ) = get_cell( cell ) == CellKind::FLOOR;
      // every building wall draws its cap over the cell above it
      const sf::Vector2i below = cell + sf::Vector2i{ 0, 1 };
      map.capped.at( cell_index( cell ) ) = in_bounds( below ) and get_cell( below ) == CellKind::WALL;
    }
  }
  const auto wanted = static_cast<std::size_t>( Sys::PersistSystem::get<Cmp::Persist::UniversityLeverRoomCount>( reg() ).get_value() );
  const auto groups = UniversityLeverRouter( std::move( map ) ).route( lever_candidates(), wanted );
  if ( groups.empty() )
  {
    SPDLOG_WARN( "No university room for a lever or chest: the authored rooms are left unlocked" );
    return;
  }
  if ( groups.size() < std::min( wanted, UniversityLeverRouter::kMaxGroups ) )
  {
    SPDLOG_WARN( "Only {} university main paths fit without overlapping", groups.size() );
  }

  const Sprites::SpriteSheet &ss_door = Sys::SpriteStore::instance().get( "sprite.university.door" );
  for ( const auto &door : m_reserved_doorways )
  {
    const bool is_central = &door == &*central;
    // a doorway to the north or south lies in a horizontal wall, one to the east or west in a vertical wall
    const std::size_t sprite_idx = door.outward.x == 0 ? Cmp::University::Door::kHorizontalSprite : Cmp::University::Door::kVerticalSprite;
    for ( int cy = door.cells.position.y; cy < door.cells.position.y + door.cells.size.y; ++cy )
    {
      for ( int cx = door.cells.position.x; cx < door.cells.position.x + door.cells.size.x; ++cx )
      {
        reg().emplace_or_replace<Cmp::University::Door>( add_blocking_tile( { cx, cy }, ss_door, sprite_idx ), is_central );
      }
    }
  }

  using Path = Cmp::University::LeverPath;
  auto add_path = [&]( Path::Group group, const UniversityLeverRouter::Line &line, entt::entity target )
  {
    const auto path_entt = reg().create();
    auto &path_cmp = reg().emplace<Path>( path_entt );
    path_cmp.group = group;
    path_cmp.target = target;
    path_cmp.dogleg.points = line.points();
    reg().emplace<Cmp::ZOrderValue>( path_entt, Path::kZOrder );
  };

  const Sprites::SpriteSheet &ss_lever = Sys::SpriteStore::instance().get( "sprite.university.lever" );
  const Sprites::SpriteSheet &ss_chest = Sys::SpriteStore::instance().get( "sprite.university.chest" );
  std::vector<Path::Group> kinds{ Path::Group::PIPES, Path::Group::WIRES, Path::Group::ADMIN };
  static_assert( UniversityLeverRouter::kMaxGroups == 3, "one kind per group" );
  std::size_t placed = 0;
  for ( const auto &group : groups )
  {
    const auto kind_it = kinds.begin() + Cmp::RandomInt{ 0, static_cast<int>( kinds.size() ) - 1 }.gen();
    const Path::Group kind = *kind_it;
    kinds.erase( kind_it );

    for ( const auto &line : group.main_path )
    {
      add_path( kind, line, entt::null );
    }
    for ( const auto &branch : group.branches )
    {
      entt::entity target_entt = entt::null;
      if ( kind == Path::Group::ADMIN )
      {
        target_entt = add_blocking_tile( branch.target, ss_chest, 0 );
        reg().emplace_or_replace<Cmp::University::Chest>( target_entt );
      }
      else
      {
        target_entt = add_blocking_tile( branch.target, ss_lever, Cmp::University::Lever::kClosedSprite );
        reg().emplace_or_replace<Cmp::University::Lever>( target_entt );
      }
      add_path( kind, branch.line, target_entt );
      ++placed;
      SPDLOG_INFO( "University {} at ({}, {})", kind == Path::Group::ADMIN ? "chest" : "lever", branch.target.x, branch.target.y );
    }
  }
  if ( placed < wanted ) { SPDLOG_WARN( "Only {} of {} university rooms with a lever or chest fit", placed, wanted ); }
}

entt::entity UniversityBuildingGenerator::add_blocking_tile( sf::Vector2i cell, const Sprites::SpriteSheet &ss, std::size_t sprite_idx )
{
  const auto entt = world_tile_at( cell );
  const Cmp::Position pos_cmp = reg().get<Cmp::Position>( entt );
  Factory::Obstacle::add_obstacle( reg(), entt );
  Factory::Obstacle::decorate_obstacle( reg(), entt, pos_cmp, ss, sprite_idx, ss.zorder( sprite_idx, pos_cmp.y() ) );
  if ( const auto reserved_sm = m_reserved_sm.lock() ) { reserved_sm->insert( entt, pos_cmp ); }
  return entt;
}

void UniversityBuildingGenerator::verify_reserved_reachable() const
{
  if ( m_reserved_doorways.empty() ) return;
  const std::vector<bool> reached = reachable_from_spawn();

  [[maybe_unused]] std::size_t unreached = 0;
  for ( const auto &door : m_reserved_doorways )
  {
    if ( reached.at( cell_index( door.cells.position ) ) ) continue;
    SPDLOG_WARN( "University authored room doorway at ({}, {}) can't be reached from the spawn antechamber", door.cells.position.x,
                 door.cells.position.y );
    ++unreached;
  }
  SPDLOG_DEBUG( "University authored rooms: {}/{} doorways reachable from the spawn antechamber", m_reserved_doorways.size() - unreached,
                m_reserved_doorways.size() );
}

sf::IntRect UniversityBuildingGenerator::bounding_box( const std::vector<sf::Vector2i> &cells )
{
  if ( cells.empty() ) return {};
  sf::Vector2i lo = cells.front();
  sf::Vector2i hi = cells.front();
  for ( const auto &cell : cells )
  {
    lo = { std::min( lo.x, cell.x ), std::min( lo.y, cell.y ) };
    hi = { std::max( hi.x, cell.x ), std::max( hi.y, cell.y ) };
  }
  return { lo, hi - lo + sf::Vector2i{ 1, 1 } };
}

sf::IntRect UniversityBuildingGenerator::footprint_cells( const sf::IntRect &outline )
{
  return { { outline.position.x, outline.position.y - 1 }, { outline.size.x, outline.size.y + 1 } };
}

bool UniversityBuildingGenerator::is_allowed_interior( sf::Vector2i interior, int min_area )
{
  return interior.x >= kMinInteriorSide and interior.y >= kMinInteriorSide and interior.x * interior.y >= min_area and
         std::max( interior.x, interior.y ) <= kMaxInteriorSideRatio * std::min( interior.x, interior.y );
}

bool UniversityBuildingGenerator::can_place( const sf::IntRect &footprint, sf::Vector2i start_cell ) const
{
  const sf::IntRect spaced{ footprint.position - sf::Vector2i{ m_clearance, m_clearance },
                            footprint.size + sf::Vector2i{ 2 * m_clearance, 2 * m_clearance } };
  if ( spaced.contains( start_cell ) ) return false;
  for ( const auto &antechamber : m_antechambers )
  {
    if ( spaced.findIntersection( footprint_cells( antechamber ) ).has_value() ) return false;
  }
  if ( is_wall_within( spaced ) ) return false;
  // off the authored rooms, and the stub and corridor start out of each of their doorways
  if ( std::ranges::any_of( m_reserved_rooms, [&]( const sf::IntRect &room ) { return spaced.findIntersection( room ).has_value(); } ) ) return false;
  const int approach = m_clearance + 1 + m_corridor_width;
  if ( std::ranges::any_of( m_reserved_doorways, [&]( const ReservedDoorway &door )
  { return spaced.findIntersection( beyond_rect( door.cells, door.outward, approach ) ).has_value(); } ) )
  {
    return false;
  }
  return not is_area_blocked( footprint );
}

bool UniversityBuildingGenerator::is_wall_within( const sf::IntRect &cells ) const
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

bool UniversityBuildingGenerator::is_area_blocked( const sf::IntRect &cells ) const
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

sf::Vector2i UniversityBuildingGenerator::corridor_anchor( const sf::IntRect &outline ) const
{
  const int half = ( m_corridor_width - 1 ) / 2;
  return interior_centre( outline ) - sf::Vector2i{ half, half };
}

void UniversityBuildingGenerator::carve_corridor( sf::Vector2i from, sf::Vector2i to, bool horizontal_first )
{
  // the preferred L-shape, else the other one, else a route around whatever authored room is in the way
  for ( const bool h_first : std::array{ horizontal_first, not horizontal_first } )
  {
    const auto legs = corridor_legs( from, to, h_first );
    if ( std::ranges::any_of( legs, [&]( const sf::IntRect &leg ) { return is_carve_blocked( leg ); } ) ) continue;
    for ( const auto &leg : legs )
    {
      carve( leg );
    }
    return;
  }

  const auto route = route_corridor( from, to );
  if ( route.empty() )
  {
    SPDLOG_WARN( "No university corridor route around the authored rooms from ({}, {}) to ({}, {})", from.x, from.y, to.x, to.y );
    for ( const auto &leg : corridor_legs( from, to, horizontal_first ) )
    {
      carve( leg );
    }
    return;
  }
  for ( const auto &anchor : route )
  {
    carve( sf::IntRect{ anchor, { m_corridor_width, m_corridor_width } } );
  }
}

std::array<sf::IntRect, 2> UniversityBuildingGenerator::corridor_legs( sf::Vector2i from, sf::Vector2i to, bool horizontal_first ) const
{
  const int w = m_corridor_width;
  // the corner cell is where the first leg ends and the second begins
  const sf::Vector2i corner = horizontal_first ? sf::Vector2i{ to.x, from.y } : sf::Vector2i{ from.x, to.y };
  auto leg = [&]( sf::Vector2i a, sf::Vector2i b )
  {
    const sf::Vector2i lo{ std::min( a.x, b.x ), std::min( a.y, b.y ) };
    const sf::Vector2i hi{ std::max( a.x, b.x ), std::max( a.y, b.y ) };
    return sf::IntRect{ lo, hi - lo + sf::Vector2i{ w, w } };
  };
  return { leg( from, corner ), leg( corner, to ) };
}

std::vector<sf::Vector2i> UniversityBuildingGenerator::route_corridor( sf::Vector2i from, sf::Vector2i to ) const
{
  const int w = m_corridor_width;
  // an anchor is usable if its whole corridor-wide block can be carved and crosses no authored room
  auto usable = [&]( sf::Vector2i anchor )
  {
    const sf::IntRect block{ anchor, { w, w } };
    return carvable( block ) == block and not is_carve_blocked( block );
  };
  if ( not in_bounds( from ) or not in_bounds( to ) ) return {};

  // Dijkstra over (anchor cell, heading) states: a step costs 1, a turn kTurnCost more
  constexpr int kHeadings = static_cast<int>( kNeighbours4.size() );
  auto state_of = [&]( sf::Vector2i cell, int heading ) { return ( cell_index( cell ) * kHeadings ) + static_cast<std::size_t>( heading ); };
  auto cell_of = [&]( std::size_t state )
  {
    const auto idx = static_cast<int>( state / kHeadings );
    return sf::Vector2i{ idx % m_map_size.x, idx / m_map_size.x };
  };
  constexpr std::size_t kNone = std::numeric_limits<std::size_t>::max();
  std::vector<int> dist( m_mask.size() * kHeadings, std::numeric_limits<int>::max() );
  std::vector<std::size_t> prev( m_mask.size() * kHeadings, kNone );
  using Entry = std::pair<int, std::size_t>;
  std::priority_queue<Entry, std::vector<Entry>, std::greater<>> open;
  for ( int heading = 0; heading < kHeadings; ++heading )
  {
    dist.at( state_of( from, heading ) ) = 0;
    open.emplace( 0, state_of( from, heading ) );
  }

  std::optional<std::size_t> goal;
  while ( not open.empty() )
  {
    const auto [cost, state] = open.top();
    open.pop();
    if ( cost > dist.at( state ) ) continue;
    const sf::Vector2i cell = cell_of( state );
    if ( cell == to )
    {
      goal = state;
      break;
    }
    const int heading = static_cast<int>( state % kHeadings );
    for ( int next_heading = 0; next_heading < kHeadings; ++next_heading )
    {
      const sf::Vector2i next = cell + kNeighbours4.at( static_cast<std::size_t>( next_heading ) );
      if ( not in_bounds( next ) or ( next != to and not usable( next ) ) ) continue;
      const int next_cost = cost + 1 + ( next_heading == heading ? 0 : kTurnCost );
      const std::size_t next_state = state_of( next, next_heading );
      if ( next_cost >= dist.at( next_state ) ) continue;
      dist.at( next_state ) = next_cost;
      prev.at( next_state ) = state;
      open.emplace( next_cost, next_state );
    }
  }
  if ( not goal ) return {};

  std::vector<sf::Vector2i> route;
  for ( std::size_t state = *goal; state != kNone; state = prev.at( state ) )
  {
    route.push_back( cell_of( state ) );
  }
  std::ranges::reverse( route );
  return route;
}

sf::IntRect UniversityBuildingGenerator::carvable( const sf::IntRect &cells ) const
{
  // floor stays two cells off the left/right/bottom edge and three off the top: room for the boundary, a wall and
  // (at the top) the wall's cap
  const sf::Vector2i lo{ std::max( cells.position.x, 2 ), std::max( cells.position.y, 3 ) };
  const sf::Vector2i hi{ std::min( cells.position.x + cells.size.x - 1, m_map_size.x - 3 ),
                         std::min( cells.position.y + cells.size.y - 1, m_map_size.y - 3 ) };
  return { lo, hi - lo + sf::Vector2i{ 1, 1 } };
}

bool UniversityBuildingGenerator::is_carve_blocked( const sf::IntRect &cells ) const
{
  const sf::IntRect area = carvable( cells );
  for ( int cy = area.position.y; cy < area.position.y + area.size.y; ++cy )
  {
    for ( int cx = area.position.x; cx < area.position.x + area.size.x; ++cx )
    {
      const CellKind kind = get_cell( { cx, cy } );
      if ( kind == CellKind::RESERVED or kind == CellKind::SCENE_WALL ) return true;
    }
  }
  return false;
}

void UniversityBuildingGenerator::carve( const sf::IntRect &cells )
{
  const sf::IntRect area = carvable( cells );
  for ( int cy = area.position.y; cy < area.position.y + area.size.y; ++cy )
  {
    for ( int cx = area.position.x; cx < area.position.x + area.size.x; ++cx )
    {
      const sf::Vector2i cell{ cx, cy };
      // authored rooms and the scene's walls stay as authored
      if ( get_cell( cell ) == CellKind::RESERVED or get_cell( cell ) == CellKind::SCENE_WALL ) continue;
      set_cell( cell, CellKind::FLOOR );
    }
  }
}

bool UniversityBuildingGenerator::in_bounds( sf::Vector2i cell ) const
{
  return cell.x >= 0 and cell.y >= 0 and cell.x < m_map_size.x and cell.y < m_map_size.y;
}

std::size_t UniversityBuildingGenerator::cell_index( sf::Vector2i cell ) const
{
  return ( static_cast<std::size_t>( cell.y ) * static_cast<std::size_t>( m_map_size.x ) ) + static_cast<std::size_t>( cell.x );
}

UniversityBuildingGenerator::CellKind UniversityBuildingGenerator::get_cell( sf::Vector2i cell ) const
{
  //
  return m_mask.at( cell_index( cell ) );
}

void UniversityBuildingGenerator::set_cell( sf::Vector2i cell, CellKind kind )
{
  //
  m_mask.at( cell_index( cell ) ) = kind;
}

entt::entity UniversityBuildingGenerator::world_tile_at( sf::Vector2i cell )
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
