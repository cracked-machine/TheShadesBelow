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
#include <Components/University/Antechamber.hpp>
#include <Components/University/Chest.hpp>
#include <Components/University/CorridorBlock.hpp>
#include <Components/University/Door.hpp>
#include <Components/University/Lever.hpp>
#include <Components/University/LeverPath.hpp>
#include <Components/University/ObjectiveRoom.hpp>
#include <Components/University/Room.hpp>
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
#include <Utils/Cardinal.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Maths.hpp>
#include <Utils/Utils.hpp>

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
#include <queue>
#include <random>
#include <ranges>
#include <set>
#include <unordered_map>
#include <utility>

namespace Game::Sys::ProcGen
{

namespace
{

//! @brief The diagonal step between a direction and the next one clockwise, e.g. East gives south-east.
constexpr sf::Vector2i diagonal_step( Utils::Cardinal dir )
{
  return dir.step() + dir.next().step();
}

//! @brief Whether `pred` holds for any of the eight neighbour steps, orthogonal and diagonal.
template <typename Pred>
bool any_neighbour8( Pred pred )
{
  for ( const Utils::Cardinal dir : Utils::Cardinal() )
  {
    if ( pred( dir.step() ) or pred( diagonal_step( dir ) ) ) return true;
  }
  return false;
}

//! @brief Centre cell of an antechamber's interior.
sf::Vector2i interior_centre( const sf::IntRect &outline )
{
  return outline.position + outline.size / 2;
}

//! @brief The unit step out of each spawn antechamber side a corridor leaves from: north, east and south.
constexpr std::array<Utils::Cardinal, 3> kSpawnExits{ Utils::Cardinal::North, Utils::Cardinal::East, Utils::Cardinal::South };

//! @brief The `length` cells deep strip running alongside `cells`, on its `dir` side.
sf::IntRect beyond_rect( const sf::IntRect &cells, sf::Vector2i dir, int length )
{
  if ( dir.x < 0 ) return { { cells.position.x - length, cells.position.y }, { length, cells.size.y } };
  if ( dir.x > 0 ) return { { cells.position.x + cells.size.x, cells.position.y }, { length, cells.size.y } };
  if ( dir.y < 0 ) return { { cells.position.x, cells.position.y - length }, { cells.size.x, length } };
  return { { cells.position.x, cells.position.y + cells.size.y }, { cells.size.x, length } };
}

//! @brief Top-left cell of the `width` x `width` corridor anchor at the far end of a `stub` cells deep strip out of
//!        `cells` along `dir`: centred across `cells`, and wholly outside them even when the stub is shorter than the
//!        corridor is wide.
sf::Vector2i stub_anchor( const sf::IntRect &cells, sf::Vector2i dir, int stub, int width )
{
  const int reach = std::max( stub, width );
  if ( dir.y != 0 )
  {
    const int x = cells.position.x + ( ( cells.size.x - width ) / 2 );
    return { x, dir.y < 0 ? cells.position.y - reach : cells.position.y + cells.size.y + reach - width };
  }
  const int y = cells.position.y + ( ( cells.size.y - width ) / 2 );
  return { dir.x < 0 ? cells.position.x - reach : cells.position.x + cells.size.x + reach - width, y };
}

//! @brief Destroy every entity holding any of the components T.
template <typename... T>
void destroy_all( entt::registry &reg )
{
  ( reg.destroy( reg.view<T>().begin(), reg.view<T>().end() ), ... );
}

//! @brief 4-connected flood fill from `seed` over the in-bounds cells `accept` lets through, marking them in `visited`.
//! @param size Map size in grid cells; `visited` is row-major over it.
//! @return The cells reached, `seed` included.
template <typename Accept>
std::vector<sf::Vector2i> flood_fill( sf::Vector2i seed, sf::Vector2i size, std::vector<bool> &visited, Accept accept )
{
  auto index = [&]( sf::Vector2i cell ) { return Utils::Grid::cell_index( cell, size.x ); };
  auto in_bounds = [&]( sf::Vector2i cell ) { return cell.x >= 0 and cell.y >= 0 and cell.x < size.x and cell.y < size.y; };
  std::vector<sf::Vector2i> component;
  std::vector<sf::Vector2i> stack{ seed };
  visited.at( index( seed ) ) = true;
  while ( not stack.empty() )
  {
    const sf::Vector2i cell = stack.back();
    stack.pop_back();
    component.push_back( cell );
    for ( const Utils::Cardinal dir : Utils::Cardinal() )
    {
      const sf::Vector2i next = cell + dir.step();
      if ( not in_bounds( next ) or visited.at( index( next ) ) or not accept( next ) ) continue;
      visited.at( index( next ) ) = true;
      stack.push_back( next );
    }
  }
  return component;
}

} // namespace

template <typename T>
std::vector<const T *> UniversityBuildingGenerator::in_creation_order() const
{
  std::vector<const T *> components;
  for ( const auto &[entt, cmp] : reg().view<T>().each() )
  {
    components.push_back( &cmp );
  }
  std::ranges::reverse( components );
  return components;
}

void UniversityBuildingGenerator::init(
    const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &item_sm,
    const PathFinding::SpatialHashGridSharedPtr &world_tile_sm, const PathFinding::SpatialHashGridSharedPtr &building_sm
)
{
  m_reserved_sm = reserved_sm;
  m_item_sm = item_sm;
  m_world_tile_sm = world_tile_sm;
  m_building_sm = building_sm;
}

void UniversityBuildingGenerator::generate(
    sf::Vector2u map_grid_size, const sf::IntRect &spawn_cells, const std::vector<sf::Vector2i> &objective_cells
)
{
  reset( map_grid_size );

  // 0. the scene's own structures: its walls, and the authored rooms everything below leaves alone
  mark_boundary();
  mark_objective_rooms( objective_cells );

  // 1. antechambers: the spawn area is the first one, then the random ones
  // the whole spawn area is floor, map edge margin and scene walls included (not carve(), which keeps clear of both),
  // so no building wall is ever put inside it
  const auto spawn_entt = reg().create();
  reg().emplace<Cmp::University::Antechamber>( spawn_entt, spawn_cells, true );
  for ( const sf::Vector2i cell : Utils::Grid::cells( spawn_cells ) )
  {
    if ( in_bounds( cell ) ) set_cell( cell, CellKind::FLOOR );
  }
  add_floor_to_building_grid( spawn_entt, spawn_cells );
  const sf::Vector2f start_px = Utils::scene_setting<Cmp::SceneSettings::PlayerStartPosition>( reg() ).position;
  place_antechambers( Utils::Grid::px_to_cell( start_px ) );

  // 2. corridors, including one out of each authored room doorway
  connect_spawn_antechamber();
  connect_antechambers();
  connect_objective_doorways();

  // 3. walls around every antechamber and corridor
  mark_walls();

  // 4. rooms in the space left over
  const std::size_t room_count = carve_rooms();

  // 5. wall and cap entities, including the rooms' partition walls
  build_wall_entities();
  verify_objective_reachable();

  // 6. close off the authored rooms until the right lever is pulled
  place_levers_and_doors();

  SPDLOG_INFO(
      "Generated university building: {} antechambers (plus the spawn antechamber), {} rooms, {} authored rooms",
      reg().view<Cmp::University::Antechamber>().size() - 1,
      room_count,
      reg().view<Cmp::University::ObjectiveRoom>().size()
  );
}

void UniversityBuildingGenerator::reset( sf::Vector2u map_grid_size )
{
  m_map_size = sf::Vector2i( map_grid_size );
  m_mask.assign( std::size_t{ map_grid_size.x } * map_grid_size.y, CellKind::EMPTY );
  m_corridor_count = 0;
  // the structures of an earlier call, so the views below only see this call's
  destroy_all<Cmp::University::Antechamber, Cmp::University::CorridorBlock, Cmp::University::Room, Cmp::University::ObjectiveRoom>( reg() );
  if ( const auto building_sm = m_building_sm.lock() ) building_sm->clear();

  // clamped, so out of range saved settings can't produce empty corridors or a negative clearance
  m_clearance = std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversityAntechamberClearance>( reg() ).get_value() );
  m_corridor_width = std::max( 1, Sys::PersistSystem::get<Cmp::Persist::UniversityCorridorWidth>( reg() ).get_value() );

  // one generator per call, seeded from the global seed when one is set, so a seeded run is repeatable
  m_rng.seed( static_cast<std::mt19937::result_type>( Cmp::RandomInt{ 0, std::numeric_limits<int>::max() }.gen() ) );
}

int UniversityBuildingGenerator::roll( int lo, int hi )
{
  return std::uniform_int_distribution<int>{ lo, std::max( lo, hi ) }( m_rng );
}

void UniversityBuildingGenerator::mark_boundary()
{
  // the scene's own walls (the boundary, authored rooms) close off whatever they border, so they never get a building
  // wall, and are never carved through
  const auto reserved_sm = m_reserved_sm.lock();
  if ( not reserved_sm ) return;
  for ( const sf::Vector2i cell : Utils::Grid::cells( m_map_size ) )
  {
    if ( not has_scene_wall( *reserved_sm, cell ) ) continue;
    set_cell( cell, CellKind::BOUNDARY );
    // the scene's wall entities go in the building grid too, see Utils::University::is_scene_wall_at()
    const Cmp::Position pos( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF );
    for ( const entt::entity e : reserved_sm->bucket_at( pos ) )
    {
      if ( reg().valid( e ) and reg().all_of<Cmp::Wall>( e ) ) add_to_building_grid( e, cell );
    }
  }
}

void UniversityBuildingGenerator::mark_objective_rooms( const std::vector<sf::Vector2i> &objective_cells )
{
  for ( const auto &cell : objective_cells )
  {
    if ( in_bounds( cell ) ) set_cell( cell, CellKind::OBJECTIVE );
  }

  std::vector<bool> in_room( m_mask.size(), false );
  for ( const auto &seed : objective_cells )
  {
    if ( not in_bounds( seed ) or in_room.at( cell_index( seed ) ) ) continue;
    auto room = flood_fill( seed, m_map_size, in_room, [&]( sf::Vector2i c ) { return get_cell( c ) == CellKind::OBJECTIVE; } );

    // doorway cells: next to the interior, but neither interior nor wall, i.e. a gap in the wall ring; each keeps the
    // step out of the room it was first found by
    std::unordered_map<std::size_t, sf::Vector2i> door_outward;
    std::vector<std::pair<sf::Vector2i, sf::Vector2i>> door_cells;
    for ( const auto &cell : room )
    {
      for ( const Utils::Cardinal dir : Utils::Cardinal() )
      {
        const sf::Vector2i d = dir.step();
        const sf::Vector2i next = cell + d;
        if ( not in_bounds( next ) or is_protected( get_cell( next ) ) ) continue;
        if ( door_outward.emplace( cell_index( next ), d ).second ) door_cells.emplace_back( next, d );
      }
    }

    // each run of adjacent doorway cells facing the same way is one doorway; a run turning a corner is split, so each
    // part gets its own straight stub and door sprite
    std::vector<bool> grouped( m_mask.size(), false );
    std::vector<Doorway> doorways;
    for ( const auto &[cell, outward] : door_cells )
    {
      if ( grouped.at( cell_index( cell ) ) ) continue;
      const sf::Vector2i dir = outward;
      const auto door = flood_fill(
          cell,
          m_map_size,
          grouped,
          [&]( sf::Vector2i c )
      {
        const auto it = door_outward.find( cell_index( c ) );
        return it != door_outward.end() and it->second == dir;
      }
      );
      doorways.push_back( Doorway{
          .cells = Utils::Grid::bounding_box( door ),
          .outward = dir,
      } );
    }

    const sf::IntRect box = Utils::Grid::bounding_box( room );
    if ( doorways.empty() )
    {
      SPDLOG_WARN( "University authored room at ({}, {}) has no doorway, it can't be reached", box.position.x, box.position.y );
    }
    SPDLOG_DEBUG(
        "University authored room at ({}, {}) interior {}x{}, {} doorways",
        box.position.x,
        box.position.y,
        box.size.x,
        box.size.y,
        doorways.size()
    );
    const auto room_entt = reg().create();
    for ( const auto &cell : room )
    {
      add_to_building_grid( room_entt, cell );
    }
    reg().emplace<Cmp::University::ObjectiveRoom>( room_entt, std::move( room ), std::move( doorways ) );
  }
}

void UniversityBuildingGenerator::place_antechambers( sf::Vector2i start_cell )
{
  const int max_count = std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversityAntechamberMaxCount>( reg() ).get_value() );
  const int min_area = Sys::PersistSystem::get<Cmp::Persist::UniversityAntechamberMinArea>( reg() ).get_value();
  const int max_area = Sys::PersistSystem::get<Cmp::Persist::UniversityAntechamberMaxArea>( reg() ).get_value();
  const int map_w = m_map_size.x;
  const int map_h = m_map_size.y;

  int placed = 0;
  int attempts = 0;
  while ( placed < max_count )
  {
    if ( attempts++ >= kMaxAttempts )
    {
      SPDLOG_WARN( "Max attempts reached when generating university antechambers, placed {}/{}.", placed, max_count );
      break;
    }

    // interior size: min_area <= iw * ih <= max_area
    const int iw = roll( kMinInteriorSide, std::max( kMinInteriorSide, max_area / kMinInteriorSide ) );
    const int ih_min = std::max( kMinInteriorSide, ( min_area + iw - 1 ) / iw );
    const int ih_max = max_area / iw;
    if ( ih_min > ih_max ) continue;
    const int ih = roll( ih_min, ih_max );
    if ( not is_allowed_interior( { iw, ih }, min_area ) ) continue;

    // outline = interior + one-cell wall ring; keep a wall column/row and the top cap row off the map edge
    if ( iw + 4 > map_w or ih + 5 > map_h ) continue;
    const sf::Vector2i origin{ roll( 1, map_w - ( iw + 3 ) ), roll( 2, map_h - ( ih + 3 ) ) };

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
    SPDLOG_DEBUG(
        "University antechamber at ({}, {}) interior {}x{} ({} cells, rolled {}x{})",
        origin.x,
        origin.y,
        interior.x,
        interior.y,
        interior.x * interior.y,
        iw,
        ih
    );
    const sf::IntRect interior_cells{ outline.position + sf::Vector2i{ 1, 1 }, interior };
    const auto antechamber_entt = reg().create();
    reg().emplace<Cmp::University::Antechamber>( antechamber_entt, interior_cells, false );
    ++placed;
    carve( interior_cells );
    add_floor_to_building_grid( antechamber_entt, interior_cells );
  }
}

void UniversityBuildingGenerator::connect_spawn_antechamber()
{
  const auto antechambers = antechamber_outlines();
  if ( antechambers.size() < 2 )
  {
    SPDLOG_WARN( "No university antechambers to connect the spawn antechamber to" );
    return;
  }

  const sf::IntRect &spawn = antechambers.front();
  const sf::IntRect interior{ spawn.position + sf::Vector2i{ 1, 1 }, spawn.size - sf::Vector2i{ 2, 2 } };
  const int w = m_corridor_width;
  // the stub runs past the spawn antechamber's clearance, so it ends beyond any antechamber's wall
  const int stub = m_clearance + 1;

  for ( const Utils::Cardinal side : kSpawnExits )
  {
    const sf::Vector2i exit = side.step();
    // a corridor-wide strip straight out of the middle of the side, ending in the corridor anchor
    const sf::Vector2i anchor = stub_anchor( interior, exit, stub, w );
    const sf::IntRect slice = exit.x == 0 ? sf::IntRect{ { anchor.x, interior.position.y }, { w, interior.size.y } }
                                          : sf::IntRect{ { interior.position.x, anchor.y }, { interior.size.x, w } };
    const unsigned int corridor_id = new_corridor();
    carve( beyond_rect( slice, exit, std::max( stub, w ) ), corridor_id );

    const auto best = nearest_antechamber( anchor, exit, false );
    if ( not best ) continue;
    // leave along the exit axis first, so the corridor never doubles back into the spawn antechamber
    carve_corridor( anchor, corridor_anchor( *best ), exit.x != 0, corridor_id );
  }
}

std::optional<sf::IntRect> UniversityBuildingGenerator::nearest_antechamber( sf::Vector2i from, sf::Vector2i dir, bool include_spawn ) const
{
  const auto antechambers = antechamber_outlines();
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
  int best_dist = std::numeric_limits<int>::max();
  int best_any_dist = std::numeric_limits<int>::max();
  // the spawn antechamber is first
  for ( std::size_t i = include_spawn ? 0 : 1; i < antechambers.size(); ++i )
  {
    const sf::Vector2i anchor = corridor_anchor( antechambers.at( i ) );
    const int d = Utils::Maths::getManhattanDistance( from, anchor );
    if ( d < best_any_dist )
    {
      best_any = i;
      best_any_dist = d;
    }
    if ( beyond( anchor ) and d < best_dist )
    {
      best = i;
      best_dist = d;
    }
  }
  if ( not best and best_any )
  {
    SPDLOG_WARN( "No university antechamber beyond ({}, {}) heading ({}, {}), linking the nearest one instead", from.x, from.y, dir.x, dir.y );
    best = best_any;
  }
  if ( not best ) return std::nullopt;
  return antechambers.at( *best );
}

std::vector<sf::IntRect> UniversityBuildingGenerator::antechamber_outlines() const
{
  std::vector<sf::IntRect> outlines;
  for ( const auto *antechamber : in_creation_order<Cmp::University::Antechamber>() )
  {
    outlines.push_back( antechamber->outline() );
  }
  return outlines;
}

unsigned int UniversityBuildingGenerator::new_corridor()
{
  return m_corridor_count++;
}

std::vector<UniversityBuildingGenerator::Doorway> UniversityBuildingGenerator::objective_doorways() const
{
  std::vector<Doorway> doorways;
  for ( const auto *room : in_creation_order<Cmp::University::ObjectiveRoom>() )
  {
    doorways.insert( doorways.end(), room->doorways.begin(), room->doorways.end() );
  }
  return doorways;
}

void UniversityBuildingGenerator::connect_antechambers()
{
  // the random antechambers only; the spawn antechamber (index 0) is linked by connect_spawn_antechamber()
  const auto antechambers = antechamber_outlines();
  const std::size_t first = 1;
  const std::size_t count = antechambers.size();
  if ( count <= first + 1 ) return;

  std::vector<sf::Vector2i> anchors;
  anchors.reserve( count );
  for ( const auto &antechamber : antechambers )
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
      const int d = Utils::Maths::getManhattanDistance( anchors.at( next ), anchors.at( i ) );
      if ( not in_tree.at( i ) and d < best_dist.at( i ) )
      {
        best_dist.at( i ) = d;
        best_from.at( i ) = next;
      }
    }
  }

  // every link as an ordered (lower, higher) pair, so either direction finds it
  auto link_key = []( std::size_t a, std::size_t b ) { return std::pair{ std::min( a, b ), std::max( a, b ) }; };
  std::set<std::pair<std::size_t, std::size_t>> linked;
  for ( const auto &[a, b] : links )
  {
    linked.insert( link_key( a, b ) );
  }

  // loops: each antechamber's nearest one it isn't linked to yet, shortest first
  const int extra_pct = std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversityCorridorExtraLinks>( reg() ).get_value() );
  const auto extra_count = static_cast<std::size_t>( std::lround( static_cast<double>( count - first ) * extra_pct / 100.0 ) );
  std::vector<std::pair<std::size_t, std::size_t>> candidates;
  for ( std::size_t i = first; i < count; ++i )
  {
    std::optional<std::size_t> nearest;
    for ( std::size_t j = first; j < count; ++j )
    {
      if ( i == j or linked.contains( link_key( i, j ) ) ) continue;
      if ( not nearest or Utils::Maths::getManhattanDistance( anchors.at( i ), anchors.at( j ) ) <
                              Utils::Maths::getManhattanDistance( anchors.at( i ), anchors.at( *nearest ) ) )
        nearest = j;
    }
    if ( not nearest ) continue;
    const auto link = link_key( i, *nearest );
    if ( std::ranges::find( candidates, link ) == candidates.end() ) candidates.push_back( link );
  }
  std::ranges::sort(
      candidates,
      {},
      [&]( const auto &l ) { return Utils::Maths::getManhattanDistance( anchors.at( l.first ), anchors.at( l.second ) ); }
  );
  const std::size_t extras = std::min( extra_count, candidates.size() );
  links.insert( links.end(), candidates.begin(), candidates.begin() + static_cast<std::ptrdiff_t>( extras ) );

  for ( const auto &[a, b] : links )
  {
    carve_corridor( anchors.at( a ), anchors.at( b ), roll( 0, 1 ) == 0, new_corridor() );
  }
  SPDLOG_DEBUG( "University corridors: {} tree links, {} extra links", count - first - 1, extras );
}

void UniversityBuildingGenerator::connect_objective_doorways()
{
  const int w = m_corridor_width;
  const int stub = m_clearance + 1;
  for ( const auto &door : objective_doorways() )
  {
    // the doorway, a straight stub out of it as wide as the doorway, and the corridor anchor at the stub's far end
    const unsigned int corridor_id = new_corridor();
    carve( door.cells, corridor_id );
    carve( beyond_rect( door.cells, door.outward, stub ), corridor_id );
    const sf::Vector2i anchor = stub_anchor( door.cells, door.outward, stub, w );
    carve( sf::IntRect{ anchor, { w, w } }, corridor_id );

    const auto target = nearest_antechamber( anchor, door.outward, true );
    if ( not target )
    {
      SPDLOG_WARN( "No university antechamber to link the authored room doorway at ({}, {}) to", door.cells.position.x, door.cells.position.y );
      continue;
    }
    // leave along the doorway axis first, straight out of the room
    carve_corridor( anchor, corridor_anchor( *target ), door.outward.x != 0, corridor_id );
  }
}

void UniversityBuildingGenerator::mark_walls()
{
  for ( const sf::Vector2i cell : Utils::Grid::cells( m_map_size ) )
  {
    if ( get_cell( cell ) != CellKind::EMPTY ) continue;
    const bool borders_floor = any_neighbour8( [&]( sf::Vector2i d ) { return in_bounds( cell + d ) and get_cell( cell + d ) == CellKind::FLOOR; } );
    if ( borders_floor ) set_cell( cell, CellKind::WALL );
  }
}

std::size_t UniversityBuildingGenerator::carve_rooms()
{
  const auto min_area = static_cast<std::size_t>( std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversityRoomMinArea>( reg() ).get_value() ) );
  const auto max_area = static_cast<std::size_t>( std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversityRoomMaxArea>( reg() ).get_value() ) );

  remove_slivers( sf::IntRect{ { 0, 0 }, m_map_size } );
  std::vector<sf::Vector2i> all_empty;
  for ( const sf::Vector2i cell : Utils::Grid::cells( m_map_size ) )
  {
    if ( get_cell( cell ) == CellKind::EMPTY ) all_empty.push_back( cell );
  }
  std::vector<std::vector<sf::Vector2i>> pending = empty_components( all_empty );
  auto push_pieces = [&]( const std::vector<sf::Vector2i> &cells )
  {
    auto pieces = empty_components( cells );
    pending.insert( pending.end(), std::make_move_iterator( pieces.begin() ), std::make_move_iterator( pieces.end() ) );
  };

  // split the leftover space until every piece fits a room, dropping the pieces too small to be one; the room entities
  // are indexed by room id
  std::vector<entt::entity> rooms;
  [[maybe_unused]] int partitions = 0;
  [[maybe_unused]] int dropped = 0;
  while ( not pending.empty() )
  {
    std::vector<sf::Vector2i> cells = std::move( pending.back() );
    pending.pop_back();
    // a later split or sliver pass may have walled some of these in, possibly cutting the piece in two
    if ( std::erase_if( cells, [&]( sf::Vector2i cell ) { return get_cell( cell ) != CellKind::EMPTY; } ) > 0 )
    {
      push_pieces( cells );
      continue;
    }
    if ( cells.empty() ) continue;

    const sf::IntRect box = Utils::Grid::bounding_box( cells );
    if ( cells.size() > max_area )
    {
      if ( split_region( cells ) )
      {
        ++partitions;
        remove_slivers( box );
        push_pieces( cells );
        continue;
      }
      SPDLOG_DEBUG(
          "University region at ({}, {}) {}x{} ({} cells) is too narrow to split, it stays one room",
          box.position.x,
          box.position.y,
          box.size.x,
          box.size.y,
          cells.size()
      );
    }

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

    for ( const auto &cell : cells )
    {
      set_cell( cell, CellKind::FLOOR );
    }
    const auto room_entt = reg().create();
    for ( const auto &cell : cells )
    {
      add_to_building_grid( room_entt, cell );
    }
    reg().emplace<Cmp::University::Room>( room_entt, rooms.size(), std::move( cells ) );
    rooms.push_back( room_entt );
  }

  const std::size_t room_count = rooms.size();
  const std::size_t sealed = add_doorways( rooms );
  SPDLOG_DEBUG(
      "University rooms: {} rooms, {} partition walls, {} pieces too small, {} rooms walled in (no doorway)",
      room_count,
      partitions,
      dropped,
      sealed
  );
  return room_count - sealed;
}

void UniversityBuildingGenerator::remove_slivers( const sf::IntRect &area )
{
  const auto clamped = area.findIntersection( sf::IntRect{ { 0, 0 }, m_map_size } );
  if ( not clamped ) return;

  auto is_empty = [&]( sf::Vector2i cell ) { return in_bounds( cell ) and get_cell( cell ) == CellKind::EMPTY; };
  bool changed = true;
  while ( changed )
  {
    changed = false;
    for ( const sf::Vector2i cell : Utils::Grid::cells( *clamped ) )
    {
      if ( not is_empty( cell ) ) continue;
      // one cell wide, across either axis
      const bool thin_x = not is_empty( cell + sf::Vector2i{ -1, 0 } ) and not is_empty( cell + sf::Vector2i{ 1, 0 } );
      const bool thin_y = not is_empty( cell + sf::Vector2i{ 0, -1 } ) and not is_empty( cell + sf::Vector2i{ 0, 1 } );
      // only touches another empty cell diagonally, through a gap the player could squeeze through
      bool pinched = false;
      for ( const Utils::Cardinal dir : Utils::Cardinal() )
      {
        pinched = pinched or
                  ( is_empty( cell + diagonal_step( dir ) ) and not is_empty( cell + dir.step() ) and not is_empty( cell + dir.next().step() ) );
      }
      if ( thin_x or thin_y or pinched )
      {
        set_cell( cell, CellKind::WALL );
        changed = true;
      }
    }
  }
}

std::vector<std::vector<sf::Vector2i>> UniversityBuildingGenerator::empty_components( const std::vector<sf::Vector2i> &seeds ) const
{
  std::vector<std::vector<sf::Vector2i>> components;
  std::vector<bool> visited( m_mask.size(), false );
  for ( const auto &seed : seeds )
  {
    if ( get_cell( seed ) != CellKind::EMPTY or visited.at( cell_index( seed ) ) ) continue;
    components.push_back( flood_fill( seed, m_map_size, visited, [&]( sf::Vector2i c ) { return get_cell( c ) == CellKind::EMPTY; } ) );
  }
  return components;
}

bool UniversityBuildingGenerator::split_region( const std::vector<sf::Vector2i> &cells )
{
  const sf::IntRect box = Utils::Grid::bounding_box( cells );
  // each side of the partition keeps at least a minimum room side
  const int min_span = ( 2 * kMinInteriorSide ) + 1;
  const bool can_split_x = box.size.x >= min_span;
  const bool can_split_y = box.size.y >= min_span;
  if ( not can_split_x and not can_split_y ) return false;

  // a vertical partition across the longer x side, else a horizontal one
  const bool vertical = can_split_x and ( box.size.x >= box.size.y or not can_split_y );
  const int lo = ( vertical ? box.position.x : box.position.y ) + kMinInteriorSide;
  const int hi = ( vertical ? box.position.x + box.size.x : box.position.y + box.size.y ) - 1 - kMinInteriorSide;
  const int line = roll( lo, hi );

  // a 4-connected region has a cell in every row and column of its bounding box, so the line always crosses it
  for ( const auto &cell : cells )
  {
    if ( ( vertical ? cell.x : cell.y ) == line ) set_cell( cell, CellKind::WALL );
  }
  return true;
}

std::size_t UniversityBuildingGenerator::add_doorways( const std::vector<entt::entity> &rooms )
{
  const int max_doorways = std::max( 1, Sys::PersistSystem::get<Cmp::Persist::UniversityRoomMaxDoorways>( reg() ).get_value() );
  std::vector<std::optional<std::size_t>> room_ids = room_grid();
  // the doorways opened so far: floor that is neither a room's nor the corridors' and antechambers'
  std::vector<bool> opened( m_mask.size(), false );

  // what a doorway would open onto: a room, or (no room) corridor/antechamber floor
  struct Side
  {
    std::optional<std::size_t> room;
    bool operator==( const Side & ) const = default;
  };
  auto side_at = [&]( sf::Vector2i cell ) -> std::optional<Side>
  {
    if ( not in_bounds( cell ) ) return std::nullopt;
    const std::size_t idx = cell_index( cell );
    if ( room_ids.at( idx ) ) return Side{ room_ids.at( idx ) };
    if ( get_cell( cell ) == CellKind::FLOOR and not opened.at( idx ) ) return Side{};
    return std::nullopt;
  };

  // a wall cell between two different sides, at least one of them a room, in a straight wall run (not a corner, not
  // next to another doorway): side `a` lies a step back from it, side `b` a step on
  struct Candidate
  {
    sf::Vector2i cell;
    sf::Vector2i step;
    Side a;
    Side b;
  };
  auto still_valid = [&]( const Candidate &door )
  {
    if ( get_cell( door.cell ) != CellKind::WALL ) return false;
    for ( const Utils::Cardinal dir : Utils::Cardinal() )
    {
      const sf::Vector2i d = dir.step();
      const bool across = side_at( door.cell - d ) == door.a and side_at( door.cell + d ) == door.b;
      if ( not across ) continue;
      const sf::Vector2i side{ d.y, d.x };
      return get_cell( door.cell + side ) != CellKind::FLOOR and get_cell( door.cell - side ) != CellKind::FLOOR;
    }
    return false;
  };

  // the map's outer ring is skipped, so every candidate's neighbours are in bounds
  std::vector<Candidate> candidates;
  for ( const sf::Vector2i cell : Utils::Grid::cells( sf::IntRect{ { 1, 1 }, m_map_size - sf::Vector2i{ 2, 2 } } ) )
  {
    if ( get_cell( cell ) != CellKind::WALL ) continue;
    for ( const auto &d : std::array{ sf::Vector2i{ 1, 0 }, sf::Vector2i{ 0, 1 } } )
    {
      const auto a = side_at( cell - d );
      const auto b = side_at( cell + d );
      if ( not a or not b or *a == *b or ( not a->room and not b->room ) ) continue;
      const auto doorway_candidate = Candidate{
          .cell = cell,
          .step = d,
          .a = *a,
          .b = *b,
      };
      if ( still_valid( doorway_candidate ) ) { candidates.push_back( doorway_candidate ); }
    }
  }

  // each room's candidates, as indices into `candidates`, so pick() only looks at its own walls
  std::vector<std::vector<std::size_t>> room_candidates( rooms.size() );
  for ( std::size_t i = 0; i < candidates.size(); ++i )
  {
    for ( const Side &side : { candidates.at( i ).a, candidates.at( i ).b } )
    {
      if ( side.room ) room_candidates.at( *side.room ).push_back( i );
    }
  }

  std::vector<bool> connected( rooms.size(), false );
  std::vector<int> doorway_count( rooms.size(), 0 );
  // the corridors and antechambers are where every room must connect to
  auto is_connected = [&]( const Side &side ) { return not side.room or connected.at( *side.room ); };
  // open the doorway, and add it to the room on each side
  auto open = [&]( const Candidate &door )
  {
    set_cell( door.cell, CellKind::FLOOR );
    opened.at( cell_index( door.cell ) ) = true;
    for ( const auto &[side, outward] : { std::pair{ door.a, door.step }, std::pair{ door.b, -door.step } } )
    {
      if ( not side.room ) continue;
      ++doorway_count.at( *side.room );
      reg()
          .get<Cmp::University::Room>( rooms.at( *side.room ) )
          .doorways.push_back( Doorway{
              .cells = sf::IntRect{ door.cell, { 1, 1 } },
              .outward = outward,
          } );
    }
  };
  // a random still-valid doorway out of `room` whose other side passes `accept`
  auto pick = [&]( std::size_t room, auto accept ) -> std::optional<Candidate>
  {
    std::vector<Candidate> options;
    for ( const std::size_t i : room_candidates.at( room ) )
    {
      const Candidate &door = candidates.at( i );
      const Side &other = door.a.room == room ? door.b : door.a;
      if ( accept( other ) and still_valid( door ) ) options.push_back( door );
    }
    if ( options.empty() ) return std::nullopt;
    return options.at( static_cast<std::size_t>( roll( 0, static_cast<int>( options.size() ) - 1 ) ) );
  };

  // connect every room: straight onto a corridor or antechamber if it can, else into a room that is already connected
  bool progress = true;
  while ( progress )
  {
    progress = false;
    for ( std::size_t room = 0; room < rooms.size(); ++room )
    {
      if ( connected.at( room ) ) continue;
      auto door = pick( room, []( const Side &other ) { return not other.room; } );
      if ( not door ) door = pick( room, is_connected );
      if ( not door ) continue;
      open( *door );
      connected.at( room ) = true;
      progress = true;
    }
  }

  // no way in: wall the room in rather than leave it sealed off
  std::size_t sealed = 0;
  for ( std::size_t room = 0; room < rooms.size(); ++room )
  {
    if ( connected.at( room ) ) continue;
    const auto room_entt = rooms.at( room );
    for ( const auto &cell : reg().get<Cmp::University::Room>( room_entt ).cells )
    {
      set_cell( cell, CellKind::WALL );
      room_ids.at( cell_index( cell ) ) = std::nullopt;
      remove_from_building_grid( room_entt, cell );
    }
    reg().destroy( room_entt );
    ++sealed;
  }

  // extra doorways, up to a random count per room, to any connected neighbour
  for ( std::size_t room = 0; room < rooms.size(); ++room )
  {
    if ( not connected.at( room ) ) continue;
    const int wanted = roll( 1, max_doorways );
    while ( doorway_count.at( room ) < wanted )
    {
      const auto door = pick( room, is_connected );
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
  for ( const sf::Vector2i cell : Utils::Grid::cells( m_map_size ) )
  {
    if ( get_cell( cell ) != CellKind::WALL ) continue;
    const auto [wall_entt, cap_entt] = Factory::Obstacle::add_building_wall( reg(), reserved_sm.get(), world_tile_at( cell ), ss_main, ss_cap );
    // so Watchman searchlights can't see through them, see Utils::Sight
    reg().emplace_or_replace<Cmp::University::Wall>( wall_entt );
    reg().emplace_or_replace<Cmp::University::WallCap>( cap_entt );
    // the cap is drawn over the cell above, see Utils::University::has_cap_at()
    add_to_building_grid( wall_entt, cell );
    if ( in_bounds( cell + sf::Vector2i{ 0, -1 } ) ) add_to_building_grid( cap_entt, cell + sf::Vector2i{ 0, -1 } );
    ++wall_count;
  }
  SPDLOG_DEBUG( "University building: {} wall cells", wall_count );
}

std::vector<std::optional<std::size_t>> UniversityBuildingGenerator::room_grid() const
{
  std::vector<std::optional<std::size_t>> room_ids( m_mask.size() );
  for ( const auto &[room_entt, room] : reg().view<Cmp::University::Room>().each() )
  {
    for ( const auto &cell : room.cells )
    {
      room_ids.at( cell_index( cell ) ) = room.id;
    }
  }
  return room_ids;
}

void UniversityBuildingGenerator::add_to_building_grid( entt::entity e, sf::Vector2i cell )
{
  const auto building_sm = m_building_sm.lock();
  if ( building_sm ) building_sm->insert( e, Cmp::Position( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF ) );
}

void UniversityBuildingGenerator::add_floor_to_building_grid( entt::entity e, const sf::IntRect &cells )
{
  for ( const sf::Vector2i cell : Utils::Grid::cells( cells ) )
  {
    if ( in_bounds( cell ) and get_cell( cell ) == CellKind::FLOOR ) add_to_building_grid( e, cell );
  }
}

void UniversityBuildingGenerator::remove_from_building_grid( entt::entity e, sf::Vector2i cell )
{
  const auto building_sm = m_building_sm.lock();
  if ( building_sm ) building_sm->remove( e, Cmp::Position( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF ) );
}

std::vector<bool> UniversityBuildingGenerator::reachable_from_spawn() const
{
  std::vector<bool> reached( m_mask.size(), false );
  const auto antechambers = antechamber_outlines();
  if ( antechambers.empty() ) return reached;
  const sf::Vector2i start = interior_centre( antechambers.front() );
  if ( not in_bounds( start ) or get_cell( start ) != CellKind::FLOOR ) return reached;
  flood_fill( start, m_map_size, reached, [&]( sf::Vector2i c ) { return get_cell( c ) == CellKind::FLOOR; } );
  return reached;
}

std::vector<sf::Vector2i> UniversityBuildingGenerator::lever_candidates()
{
  const std::vector<bool> reached = reachable_from_spawn();
  const auto room_ids = room_grid();
  std::map<std::size_t, std::vector<sf::Vector2i>> room_cells;
  for ( const sf::Vector2i cell : Utils::Grid::cells( m_map_size ) )
  {
    const auto room = room_ids.at( cell_index( cell ) );
    if ( not room or not reached.at( cell_index( cell ) ) ) continue;
    const bool clear = not any_neighbour8( [&]( sf::Vector2i d )
    { return not in_bounds( cell + d ) or room_ids.at( cell_index( cell + d ) ) != room; } );
    // the reserved grid holds the wall caps by now
    if ( clear and not is_area_blocked( sf::IntRect{ cell, { 1, 1 } } ) ) room_cells[*room].push_back( cell );
  }

  std::vector<sf::Vector2i> candidates;
  candidates.reserve( room_cells.size() );
  for ( const auto &[room, cells] : room_cells )
  {
    candidates.push_back( cells.at( static_cast<std::size_t>( roll( 0, static_cast<int>( cells.size() ) - 1 ) ) ) );
  }
  std::ranges::shuffle( candidates, m_rng );
  return candidates;
}

void UniversityBuildingGenerator::place_levers_and_doors()
{
  const auto doorways = objective_doorways();
  const auto antechambers = antechamber_outlines();
  if ( doorways.empty() or antechambers.empty() ) return;

  const sf::Vector2i spawn_centre = interior_centre( antechambers.front() );
  const Doorway central = *std::ranges::min_element(
      doorways,
      {},
      [&]( const Doorway &door ) { return Utils::Maths::getManhattanDistance( spawn_centre, door.cells.position ); }
  );

  UniversityLeverRouter::Map map{
      .size = m_map_size,
      .floor = std::vector<bool>( m_mask.size() ),
      .capped = std::vector<bool>( m_mask.size() ),
      .door = central.cells,
      .outward = central.outward,
  };
  for ( const sf::Vector2i cell : Utils::Grid::cells( m_map_size ) )
  {
    map.floor.at( cell_index( cell ) ) = get_cell( cell ) == CellKind::FLOOR;
    map.capped.at( cell_index( cell ) ) = is_capped( cell );
  }
  const auto wanted = static_cast<std::size_t>( std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversityLeverRoomCount>( reg() ).get_value() ) );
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
  for ( const auto &door : doorways )
  {
    const bool is_central = door.cells == central.cells;
    // a doorway to the north or south lies in a horizontal wall, one to the east or west in a vertical wall
    const std::size_t sprite_idx = door.outward.x == 0 ? Cmp::University::Door::kHorizontalSprite : Cmp::University::Door::kVerticalSprite;
    for ( const sf::Vector2i cell : Utils::Grid::cells( door.cells ) )
    {
      reg().emplace_or_replace<Cmp::University::Door>( add_blocking_tile( cell, ss_door, sprite_idx ), is_central );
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
    const auto kind_it = kinds.begin() + roll( 0, static_cast<int>( kinds.size() ) - 1 );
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

void UniversityBuildingGenerator::verify_objective_reachable() const
{
  const auto doorways = objective_doorways();
  if ( doorways.empty() ) return;
  const std::vector<bool> reached = reachable_from_spawn();

  [[maybe_unused]] std::size_t unreached = 0;
  for ( const auto &door : doorways )
  {
    if ( reached.at( cell_index( door.cells.position ) ) ) continue;
    SPDLOG_WARN(
        "University authored room doorway at ({}, {}) can't be reached from the spawn antechamber",
        door.cells.position.x,
        door.cells.position.y
    );
    ++unreached;
  }
  SPDLOG_DEBUG( "University authored rooms: {}/{} doorways reachable from the spawn antechamber", doorways.size() - unreached, doorways.size() );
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
  const sf::IntRect spaced{
      footprint.position - sf::Vector2i{ m_clearance, m_clearance },
      footprint.size + sf::Vector2i{ 2 * m_clearance, 2 * m_clearance }
  };
  if ( spaced.contains( start_cell ) ) return false;
  for ( const auto &antechamber : antechamber_outlines() )
  {
    if ( spaced.findIntersection( footprint_cells( antechamber ) ).has_value() ) return false;
  }
  if ( is_wall_within( spaced ) ) return false;
  // off the authored rooms, and the stub and corridor start out of each of their doorways
  for ( const auto &[room_entt, room] : reg().view<Cmp::University::ObjectiveRoom>().each() )
  {
    if ( spaced.findIntersection( room.outline() ).has_value() ) return false;
  }
  const int approach = m_clearance + 1 + m_corridor_width;
  if ( std::ranges::any_of(
           objective_doorways(),
           [&]( const Doorway &door ) { return spaced.findIntersection( beyond_rect( door.cells, door.outward, approach ) ).has_value(); }
       ) )
  {
    return false;
  }
  return not is_area_blocked( footprint );
}

bool UniversityBuildingGenerator::is_wall_within( const sf::IntRect &cells ) const
{
  const auto reserved_sm = m_reserved_sm.lock();
  if ( not reserved_sm ) return false;
  return std::ranges::any_of( Utils::Grid::cells( cells ), [&]( sf::Vector2i cell ) { return has_scene_wall( *reserved_sm, cell ); } );
}

bool UniversityBuildingGenerator::has_scene_wall( const PathFinding::SpatialHashGrid &reserved_sm, sf::Vector2i cell ) const
{
  const Cmp::Position pos( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF );
  return std::ranges::any_of( reserved_sm.at( pos ), [&]( entt::entity e ) { return reg().valid( e ) and reg().all_of<Cmp::Wall>( e ); } );
}

bool UniversityBuildingGenerator::is_area_blocked( const sf::IntRect &cells ) const
{
  const auto reserved_sm = m_reserved_sm.lock();
  const auto item_sm = m_item_sm.lock();
  return std::ranges::any_of(
      Utils::Grid::cells( cells ),
      [&]( sf::Vector2i cell )
  {
    const Cmp::Position pos( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF );
    return ( reserved_sm and not reserved_sm->at( pos ).empty() ) or ( item_sm and not item_sm->at( pos ).empty() );
  }
  );
}

sf::Vector2i UniversityBuildingGenerator::corridor_anchor( const sf::IntRect &outline ) const
{
  const int half = ( m_corridor_width - 1 ) / 2;
  return interior_centre( outline ) - sf::Vector2i{ half, half };
}

void UniversityBuildingGenerator::carve_corridor( sf::Vector2i from, sf::Vector2i to, bool horizontal_first, unsigned int corridor_id )
{
  // the preferred L-shape, else the other one, else a route around whatever authored room is in the way
  for ( const bool h_first : std::array{ horizontal_first, not horizontal_first } )
  {
    const auto legs = corridor_legs( from, to, h_first );
    if ( std::ranges::any_of( legs, [&]( const sf::IntRect &leg ) { return is_carve_blocked( leg ); } ) ) continue;
    for ( const auto &leg : legs )
    {
      carve( leg, corridor_id );
    }
    return;
  }

  const auto route = route_corridor( from, to );
  if ( route.empty() )
  {
    SPDLOG_WARN( "No university corridor route around the authored rooms from ({}, {}) to ({}, {})", from.x, from.y, to.x, to.y );
    for ( const auto &leg : corridor_legs( from, to, horizontal_first ) )
    {
      carve( leg, corridor_id );
    }
    return;
  }
  for ( const auto &anchor : route )
  {
    carve( sf::IntRect{ anchor, { m_corridor_width, m_corridor_width } }, corridor_id );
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
  constexpr int kHeadings = Utils::Cardinal::Count;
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
    for ( const Utils::Cardinal next_dir : Utils::Cardinal() )
    {
      const int next_heading = next_dir.value();
      const sf::Vector2i next = cell + next_dir.step();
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
  const sf::Vector2i hi{
      std::min( cells.position.x + cells.size.x - 1, m_map_size.x - 3 ),
      std::min( cells.position.y + cells.size.y - 1, m_map_size.y - 3 )
  };
  return { lo, hi - lo + sf::Vector2i{ 1, 1 } };
}

bool UniversityBuildingGenerator::is_carve_blocked( const sf::IntRect &cells ) const
{
  return std::ranges::any_of( Utils::Grid::cells( carvable( cells ) ), [&]( sf::Vector2i cell ) { return is_protected( get_cell( cell ) ); } );
}

void UniversityBuildingGenerator::carve( const sf::IntRect &cells, std::optional<unsigned int> corridor_id )
{
  for ( const sf::Vector2i cell : Utils::Grid::cells( carvable( cells ) ) )
  {
    // floor keeps its owner (an antechamber, or the corridor carved first); authored rooms and scene walls stay as authored
    if ( get_cell( cell ) != CellKind::EMPTY ) continue;
    set_cell( cell, CellKind::FLOOR );
    if ( not corridor_id ) continue;
    const auto block_entt = reg().create();
    reg().emplace<Cmp::University::CorridorBlock>( block_entt, cell, *corridor_id );
    add_to_building_grid( block_entt, cell );
  }
}

bool UniversityBuildingGenerator::is_capped( sf::Vector2i cell ) const
{
  const sf::Vector2i below = cell + sf::Vector2i{ 0, 1 };
  return in_bounds( below ) and get_cell( below ) == CellKind::WALL;
}

bool UniversityBuildingGenerator::is_protected( CellKind kind )
{
  return kind == CellKind::OBJECTIVE or kind == CellKind::BOUNDARY;
}

bool UniversityBuildingGenerator::in_bounds( sf::Vector2i cell ) const
{
  return cell.x >= 0 and cell.y >= 0 and cell.x < m_map_size.x and cell.y < m_map_size.y;
}

std::size_t UniversityBuildingGenerator::cell_index( sf::Vector2i cell ) const
{
  return Utils::Grid::cell_index( cell, m_map_size.x );
}

UniversityBuildingGenerator::CellKind UniversityBuildingGenerator::get_cell( sf::Vector2i cell ) const
{
  return m_mask.at( cell_index( cell ) );
}

void UniversityBuildingGenerator::set_cell( sf::Vector2i cell, CellKind kind )
{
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
