#include <Components/Obstacle.hpp>
#include <Components/Persistent/UniversityCorridorExtraLinks.hpp>
#include <Components/Persistent/UniversityCorridorHubClearance.hpp>
#include <Components/Persistent/UniversityCorridorHubMaxCount.hpp>
#include <Components/Persistent/UniversityCorridorWidth.hpp>
#include <Components/Persistent/UniversityDeskChance.hpp>
#include <Components/Persistent/UniversityDeskDecorationChance.hpp>
#include <Components/Persistent/UniversityMainRoomMaxCount.hpp>
#include <Components/Persistent/UniversityPassageKeyMaxCount.hpp>
#include <Components/Persistent/UniversityRoomLinkMaxLength.hpp>
#include <Components/Persistent/UniversityRoomMaxArea.hpp>
#include <Components/Persistent/UniversityRoomMinArea.hpp>
#include <Components/Persistent/UniversitySecretPassageMaxCount.hpp>
#include <Components/Persistent/UniversitySecretPassageMaxLength.hpp>
#include <Components/Persistent/UniversityTntBarrelMaxCount.hpp>
#include <Components/Persistent/UniversityUtilityRoomMaxCount.hpp>
#include <Components/Player/NoPath.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/University/AdminOffice.hpp>
#include <Components/University/Apparatus.hpp>
#include <Components/University/ApparatusSegment.hpp>
#include <Components/University/Chest.hpp>
#include <Components/University/CorridorBlock.hpp>
#include <Components/University/Desk.hpp>
#include <Components/University/ElectricalLab.hpp>
#include <Components/University/Lever.hpp>
#include <Components/University/LeverPath.hpp>
#include <Components/University/LeverPathOutline.hpp>
#include <Components/University/LeverPathSparks.hpp>
#include <Components/University/MechanicalLab.hpp>
#include <Components/University/ObjectiveDoor.hpp>
#include <Components/University/ObjectiveRoom.hpp>
#include <Components/University/Room.hpp>
#include <Components/University/RoomDoor.hpp>
#include <Components/University/UtilityRoom.hpp>
#include <Components/University/Wall.hpp>
#include <Components/Wall.hpp>
#include <Components/WorldTile.hpp>
#include <Components/ZOrderValue.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <Factory/UniversityFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <SceneControl/SceneData.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/ProcGen/UniversityBuildingGenerator.hpp>
#include <Systems/ProcGen/UniversityLeverRouter.hpp>
#include <Systems/Stores/ApparatusStore.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Obstacle.hpp>
#include <Utils/Cardinal.hpp>
#include <Utils/Compass.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Maths.hpp>

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <limits>
#include <numeric>
#include <optional>
#include <queue>
#include <random>
#include <ranges>
#include <set>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace Game::Sys::ProcGen
{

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

void UniversityBuildingGenerator::generate( const Scene::SceneData &scene_data, const std::vector<sf::Vector2i> &objective_cells )
{

  const auto [map_size_grid, map_size_px] = scene_data.map_size();
  const sf::FloatRect spawn_px = scene_data.get_spawn_area_bounds();
  const sf::IntRect spawn_cells{ Utils::Grid::px_to_cell( spawn_px.position ), Utils::Grid::px_to_cell( spawn_px.size ) };

  reset( map_size_grid );
  m_spawn_cells = spawn_cells;

  // 0. the scene's own structures: its walls, and the authored rooms everything below leaves alone
  mark_boundary();
  mark_objective_rooms( objective_cells );

  // 1. the corridor network: hubs, joined up, with a way in from the spawn area and into the authored rooms
  place_hubs();
  connect_spawn();
  connect_hubs();
  connect_objective_doorways();

  // 2. walls along every corridor
  mark_walls();

  // 3. rooms packed into the space left over, the rest walled in
  pack_rooms();
  wall_leftovers();

  // 4. doors where the rooms meet the corridors and each other, then corridors linking the sides left without one
  const std::size_t door_count = add_room_doors();
  const std::size_t link_count = link_rooms();

  // 4b. secret passages through the walled-in space between corridors
  const std::size_t passage_count = add_secret_passages();
  const std::size_t corridor_cells = add_corridor_blocks();

  // 5. wall and cap entities
  build_wall_entities();
  verify_objective_reachable();

  // 6. an apparatus in each lab, then close off the authored rooms until the right lever is pulled. A lab's lever is
  //    placed around its apparatus, so the apparatus comes first and is taken out again if no lever fits
  place_apparatus();
  place_levers_and_doors();
  const std::size_t apparatus_count = remove_unlevered_apparatus();

  // 7. storage, then desks, along the main rooms' walls, kept off the lever lines
  const auto [barrel_count, key_chest_count] = place_room_storage();
  const std::size_t desk_count = place_room_decorations();

  std::array<int, kMainRoomTypes.size()> type_counts{};
  for ( const auto &[interior, type] : m_main_rooms )
  {
    ++type_counts.at( static_cast<std::size_t>( std::ranges::find( kMainRoomTypes, type ) - kMainRoomTypes.begin() ) );
  }
  SPDLOG_INFO(
      "Generated university building: {} corridor hubs, {} electrical labs, {} mechanical labs, {} admin offices, {} utility "
      "rooms, {} corridor cells, {} room doors, {} room links, {} secret passages, {} authored rooms, {} apparatus, {} TNT "
      "barrels, {} passage key chests, {} desks",
      m_hubs.size(),
      type_counts.at( 0 ),
      type_counts.at( 1 ),
      type_counts.at( 2 ),
      m_utility_rooms.size(),
      corridor_cells,
      door_count,
      link_count,
      passage_count,
      reg().view<Cmp::University::ObjectiveRoom>().size(),
      apparatus_count,
      barrel_count,
      key_chest_count,
      desk_count
  );
}

void UniversityBuildingGenerator::reset( sf::Vector2u map_grid_size )
{
  m_map_size = sf::Vector2i( map_grid_size );
  m_mask.assign( std::size_t{ map_grid_size.x } * map_grid_size.y, CellKind::EMPTY );
  m_room_ids.assign( m_mask.size(), kNoRoom );
  m_keep_clear.assign( m_mask.size(), false );
  m_room_entts.clear();
  m_hubs.clear();
  m_main_rooms.clear();
  m_utility_rooms.clear();
  m_apparatus.clear();
  m_secret_passages.clear();
  m_room_count = 0;

  // the structures and doors of an earlier call, so the views below only see this call's
  Factory::University::destroy_building( reg(), m_reserved_sm.lock() );
  if ( const auto building_sm = m_building_sm.lock() ) building_sm->clear();

  // clamped, so out of range saved settings can't produce empty corridors or a negative clearance
  m_hub_clearance = std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversityCorridorHubClearance>( reg() ).get_value() );
  m_corridor_width = std::max( 1, Sys::PersistSystem::get<Cmp::Persist::UniversityCorridorWidth>( reg() ).get_value() );

  // one generator per call, seeded from the global seed when one is set, so a seeded run is repeatable
  const auto seed = static_cast<std::mt19937::result_type>( Cmp::RandomInt{ 0, std::numeric_limits<int>::max() }.gen() );
  m_rng.seed( seed );
  SPDLOG_INFO( "University building seed: {}", seed );
}

int UniversityBuildingGenerator::roll( int lo, int hi )
{
  return std::uniform_int_distribution<int>{ lo, std::max( lo, hi ) }( m_rng );
}

void UniversityBuildingGenerator::mark_boundary()
{
  // the scene's own walls (the boundary, authored rooms) close off whatever they border, so they never get a building
  // wall, and are never built over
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
    auto room = Utils::Grid::flood_fill( seed, m_map_size, in_room, [&]( sf::Vector2i c ) { return get_cell( c ) == CellKind::OBJECTIVE; } );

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
        if ( not in_bounds( next ) ) continue;
        const CellKind kind = get_cell( next );
        if ( kind == CellKind::OBJECTIVE or kind == CellKind::BOUNDARY ) continue;
        if ( door_outward.emplace( cell_index( next ), d ).second ) door_cells.emplace_back( next, d );
      }
    }

    // each run of adjacent doorway cells facing the same way is one doorway; a run turning a corner is split, so each
    // part gets its own door sprite
    std::vector<bool> grouped( m_mask.size(), false );
    std::vector<Cmp::University::StructureBase::Doorway> doorways;
    for ( const auto &[cell, outward] : door_cells )
    {
      if ( grouped.at( cell_index( cell ) ) ) continue;
      const sf::Vector2i dir = outward;
      const auto door = Utils::Grid::flood_fill(
          cell,
          m_map_size,
          grouped,
          [&]( sf::Vector2i c )
      {
        const auto it = door_outward.find( cell_index( c ) );
        return it != door_outward.end() and it->second == dir;
      }
      );
      doorways.push_back( Cmp::University::StructureBase::Doorway{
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

void UniversityBuildingGenerator::place_hubs()
{
  // the whole spawn area is corridor, map edge margin and scene walls included (not carve(), which keeps clear of both),
  // so no building wall is ever put inside it
  for ( const sf::Vector2i cell : Utils::Grid::cells( m_spawn_cells ) )
  {
    if ( in_bounds( cell ) and get_cell( cell ) != CellKind::OBJECTIVE ) set_cell( cell, CellKind::CORRIDOR );
  }
  const int w = m_corridor_width;
  const int half = ( w - 1 ) / 2;
  m_hubs.push_back( m_spawn_cells.position + ( m_spawn_cells.size / 2 ) - sf::Vector2i{ half, half } );

  const int max_count = std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversityCorridorHubMaxCount>( reg() ).get_value() );
  int placed = 0;
  int attempts = 0;
  while ( placed < max_count )
  {
    if ( attempts++ >= kMaxAttempts )
    {
      SPDLOG_WARN( "Max attempts reached when placing university corridor hubs, placed {}/{}.", placed, max_count );
      break;
    }
    // the block keeps the floor margin, see is_carvable()
    const sf::IntRect block{ { roll( 2, m_map_size.x - 2 - w ), roll( 3, m_map_size.y - 2 - w ) }, { w, w } };
    if ( not can_place_hub( block ) ) continue;
    m_hubs.push_back( block.position );
    carve( block );
    ++placed;
  }
}

bool UniversityBuildingGenerator::can_place_hub( const sf::IntRect &block ) const
{
  if ( carvable( block ) != block ) return false;
  const sf::IntRect spaced = Utils::Grid::expanded( block, m_hub_clearance );
  if ( spaced.findIntersection( m_spawn_cells ).has_value() ) return false;
  const sf::Vector2i size{ m_corridor_width, m_corridor_width };
  if ( std::ranges::any_of( m_hubs, [&]( sf::Vector2i hub ) { return spaced.findIntersection( sf::IntRect{ hub, size } ).has_value(); } ) )
  {
    return false;
  }
  // off the authored rooms, and the stub and corridor start out of each of their doorways
  for ( const auto &[room_entt, room] : reg().view<Cmp::University::ObjectiveRoom>().each() )
  {
    if ( spaced.findIntersection( room.outline() ).has_value() ) return false;
  }
  const int approach = m_hub_clearance + 1 + m_corridor_width;
  auto blocks_approach = [&]( const Cmp::University::StructureBase::Doorway &door )
  { return spaced.findIntersection( Utils::Grid::beyond_rect( door.cells, door.outward, approach ) ).has_value(); };
  if ( std::ranges::any_of( objective_doorways(), blocks_approach ) ) return false;
  if ( is_wall_within( Utils::Grid::expanded( block, 1 ) ) ) return false;
  return not is_area_blocked( block );
}

std::optional<sf::Vector2i> UniversityBuildingGenerator::nearest_hub( sf::Vector2i from, sf::Vector2i dir, bool include_spawn ) const
{
  const int w = m_corridor_width;
  // whether a hub lies past the corridor at `from`, heading `dir`
  auto beyond = [&]( sf::Vector2i c )
  {
    if ( dir.x < 0 ) return c.x < from.x;
    if ( dir.x > 0 ) return c.x > from.x + w - 1;
    if ( dir.y < 0 ) return c.y < from.y;
    return c.y > from.y + w - 1;
  };
  std::optional<sf::Vector2i> best;
  std::optional<sf::Vector2i> best_any;
  int best_dist = std::numeric_limits<int>::max();
  int best_any_dist = std::numeric_limits<int>::max();
  // the spawn hub is first
  for ( std::size_t i = include_spawn ? 0 : 1; i < m_hubs.size(); ++i )
  {
    const sf::Vector2i hub = m_hubs.at( i );
    const int d = Utils::Maths::getManhattanDistance( from, hub );
    if ( d < best_any_dist )
    {
      best_any = hub;
      best_any_dist = d;
    }
    if ( beyond( hub ) and d < best_dist )
    {
      best = hub;
      best_dist = d;
    }
  }
  if ( not best and best_any )
  {
    SPDLOG_WARN( "No university corridor hub beyond ({}, {}) heading ({}, {}), linking the nearest one instead", from.x, from.y, dir.x, dir.y );
    best = best_any;
  }
  return best;
}

void UniversityBuildingGenerator::connect_spawn()
{
  if ( m_hubs.size() < 2 )
  {
    SPDLOG_WARN( "No university corridor hubs to connect the spawn area to" );
    return;
  }
  const int w = m_corridor_width;
  // the stub runs past the hub clearance, so it ends clear of the spawn area's walls
  const int stub = m_hub_clearance + 1;

  // The spawn area sides a corridor leaves from: north, east and south.
  for ( const auto side : Utils::Cardinal() )
  {
    if ( side == Utils::Cardinal::West ) continue;
    const sf::Vector2i exit = side.step();
    // a corridor-wide strip straight out of the middle of the side, ending in the corridor anchor
    const sf::Vector2i anchor = Utils::Grid::centred_square_outside_of( m_spawn_cells, exit, std::max( stub, w ), w ).position;
    const sf::IntRect slice = exit.x == 0 ? sf::IntRect{ { anchor.x, m_spawn_cells.position.y }, { w, m_spawn_cells.size.y } }
                                          : sf::IntRect{ { m_spawn_cells.position.x, anchor.y }, { m_spawn_cells.size.x, w } };
    carve( Utils::Grid::beyond_rect( slice, exit, std::max( stub, w ) ) );

    const auto best = nearest_hub( anchor, exit, false );
    if ( not best ) continue;
    // leave along the exit axis first, so the corridor never doubles back into the spawn area
    carve_corridor( anchor, *best, exit.x != 0 );
  }
}

void UniversityBuildingGenerator::connect_hubs()
{
  // the random hubs only; the spawn hub (index 0) is linked by connect_spawn()
  const std::size_t first = 1;
  const std::size_t count = m_hubs.size();
  if ( count <= first + 1 ) return;
  auto dist = [&]( std::size_t a, std::size_t b ) { return Utils::Maths::getManhattanDistance( m_hubs.at( a ), m_hubs.at( b ) ); };

  // Prim's minimum spanning tree over the hubs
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
      if ( not in_tree.at( i ) and dist( next, i ) < best_dist.at( i ) )
      {
        best_dist.at( i ) = dist( next, i );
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

  // loops: each hub's nearest one it isn't linked to yet, shortest first
  const int extra_pct = std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversityCorridorExtraLinks>( reg() ).get_value() );
  const auto extra_count = static_cast<std::size_t>( std::lround( static_cast<double>( count - first ) * extra_pct / 100.0 ) );
  std::vector<std::pair<std::size_t, std::size_t>> candidates;
  for ( std::size_t i = first; i < count; ++i )
  {
    std::optional<std::size_t> nearest;
    for ( std::size_t j = first; j < count; ++j )
    {
      if ( i == j or linked.contains( link_key( i, j ) ) ) continue;
      if ( not nearest or dist( i, j ) < dist( i, *nearest ) ) nearest = j;
    }
    if ( not nearest ) continue;
    const auto link = link_key( i, *nearest );
    if ( std::ranges::find( candidates, link ) == candidates.end() ) candidates.push_back( link );
  }
  std::ranges::sort( candidates, {}, [&]( const auto &l ) { return dist( l.first, l.second ); } );
  const std::size_t extras = std::min( extra_count, candidates.size() );
  links.insert( links.end(), candidates.begin(), candidates.begin() + static_cast<std::ptrdiff_t>( extras ) );

  for ( const auto &[a, b] : links )
  {
    carve_corridor( m_hubs.at( a ), m_hubs.at( b ), roll( 0, 1 ) == 0 );
  }
  SPDLOG_DEBUG( "University corridors: {} tree links, {} extra links", count - first - 1, extras );
}

void UniversityBuildingGenerator::connect_objective_doorways()
{
  const int w = m_corridor_width;
  const int stub = m_hub_clearance + 1;
  for ( const auto &door : objective_doorways() )
  {
    // the doorway, a straight stub out of it as wide as the doorway, and the corridor anchor at the stub's far end
    carve( door.cells );
    carve( Utils::Grid::beyond_rect( door.cells, door.outward, stub ) );
    const sf::IntRect anchor_block = Utils::Grid::centred_square_outside_of( door.cells, door.outward, std::max( stub, w ), w );
    carve( anchor_block );
    const sf::Vector2i anchor = anchor_block.position;

    const auto target = nearest_hub( anchor, door.outward, true );
    if ( not target )
    {
      SPDLOG_WARN( "No university corridor hub to link the authored room doorway at ({}, {}) to", door.cells.position.x, door.cells.position.y );
      continue;
    }
    // leave along the doorway axis first, straight out of the room
    carve_corridor( anchor, *target, door.outward.x != 0 );
  }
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
      std::min( cells.position.y + cells.size.y - 1, m_map_size.y - 3 ),
  };
  return { lo, hi - lo + sf::Vector2i{ 1, 1 } };
}

bool UniversityBuildingGenerator::is_carve_blocked( const sf::IntRect &cells ) const
{
  return std::ranges::any_of( Utils::Grid::cells( carvable( cells ) ), [&]( sf::Vector2i cell ) { return is_protected( get_cell( cell ) ); } );
}

void UniversityBuildingGenerator::carve( const sf::IntRect &cells )
{
  for ( const sf::Vector2i cell : Utils::Grid::cells( carvable( cells ) ) )
  {
    // authored rooms and scene walls stay as authored
    if ( get_cell( cell ) == CellKind::EMPTY ) set_cell( cell, CellKind::CORRIDOR );
  }
}

void UniversityBuildingGenerator::mark_walls()
{
  for ( const sf::Vector2i cell : Utils::Grid::cells( m_map_size ) )
  {
    if ( get_cell( cell ) != CellKind::EMPTY ) continue;
    const bool borders_corridor = std::ranges::any_of(
        Utils::Compass::all(),
        [&]( Utils::Compass d ) { return in_bounds( cell + d.step() ) and get_cell( cell + d.step() ) == CellKind::CORRIDOR; }
    );
    if ( borders_corridor ) set_cell( cell, CellKind::WALL );
  }
}

template <typename Tag>
void UniversityBuildingGenerator::add_room( const sf::IntRect &interior )
{
  const std::size_t id = m_room_count++;
  for ( const sf::Vector2i cell : Utils::Grid::cells( Utils::Grid::expanded( interior, 1 ) ) )
  {
    if ( interior.contains( cell ) )
    {
      set_cell( cell, CellKind::ROOM );
      m_room_ids.at( cell_index( cell ) ) = id;
    }
    // the walls between rooms: the rest of the ring is a corridor's or another room's wall already
    else if ( get_cell( cell ) == CellKind::EMPTY ) { set_cell( cell, CellKind::WALL ); }
  }
  const auto room_entt = reg().create();
  reg().emplace<Cmp::University::Room>( room_entt, id, interior );
  m_room_entts.push_back( room_entt );
  reg().emplace<Tag>( room_entt );
  for ( const sf::Vector2i cell : Utils::Grid::cells( interior ) )
  {
    add_to_building_grid( room_entt, cell );
  }
}

void UniversityBuildingGenerator::pack_rooms()
{
  const int max_main = std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversityMainRoomMaxCount>( reg() ).get_value() );
  const int max_utility = std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversityUtilityRoomMaxCount>( reg() ).get_value() );
  const int min_area = Sys::PersistSystem::get<Cmp::Persist::UniversityRoomMinArea>( reg() ).get_value();
  const int max_area = Sys::PersistSystem::get<Cmp::Persist::UniversityRoomMaxArea>( reg() ).get_value();

  std::array<int, kMainRoomTypes.size()> counts{};
  std::size_t turn = 0;
  // every pass fills part of the space (with a room or with wall), so this always ends
  while ( const auto space = largest_empty_rect() )
  {
    if ( space->size.x < kMinInteriorSide or space->size.y < kMinInteriorSide ) break;

    // A corner of the space for a room of `room_size`, one whose walls reach a corridor or a room so the room can be
    // reached; with `on_corridor`, one with a wall onto a corridor, all of which are main corridors until link_rooms()
    auto find_corner = [&]( sf::Vector2i room_size, bool on_corridor ) -> std::optional<sf::Vector2i>
    {
      const sf::Vector2i lo = space->position;
      const sf::Vector2i hi = space->position + space->size - room_size;
      std::array<sf::Vector2i, 4> corners{ lo, sf::Vector2i{ hi.x, lo.y }, sf::Vector2i{ lo.x, hi.y }, hi };
      std::ranges::shuffle( corners, m_rng );
      for ( const sf::Vector2i origin : corners )
      {
        for ( const Utils::Cardinal side : Utils::Cardinal() )
        {
          // a corridor is a side's best run, so its door goes onto the corridor
          const auto run = door_run( sf::IntRect{ origin, room_size }, side.step(), m_room_count );
          if ( run and ( not on_corridor or get_cell( run->cell + side.step() ) == CellKind::CORRIDOR ) ) return origin;
        }
      }
      return std::nullopt;
    };

    // a main room while any type is short, its types taking turns, with a door onto a main corridor so its lever or
    // chest line can reach it; else a utility room
    std::optional<Cmp::University::LeverPath::Group> type;
    std::optional<sf::Vector2i> size;
    std::optional<sf::Vector2i> corner;
    // a main room size with no corner on a corridor, walled in if no utility room is made instead
    std::optional<sf::Vector2i> unplaced;
    if ( std::ranges::any_of( counts, [&]( int count ) { return count < max_main; } ) )
    {
      while ( counts.at( turn % counts.size() ) >= max_main )
      {
        ++turn;
      }
      size = roll_main_size( space->size, min_area, max_area );
      if ( size ) corner = find_corner( *size, true );
      if ( corner ) { type = kMainRoomTypes.at( turn % counts.size() ); }
      else { unplaced = std::exchange( size, std::nullopt ); }
    }
    if ( not size and static_cast<int>( m_utility_rooms.size() ) < max_utility )
    {
      size = sf::Vector2i{
          std::min( roll( kUtilityMinSide, kUtilityMaxSide ), space->size.x ),
          std::min( roll( kUtilityMinSide, kUtilityMaxSide ), space->size.y ),
      };
      corner = find_corner( *size, false );
    }
    if ( not size )
    {
      wall_in( unplaced ? sf::IntRect{ space->position, *unplaced } : *space );
      continue;
    }
    if ( not corner )
    {
      wall_in( sf::IntRect{ space->position, *size } );
      continue;
    }

    const sf::IntRect interior{ *corner, *size };
    if ( not type )
    {
      m_utility_rooms.push_back( interior );
      add_room<Cmp::University::UtilityRoom>( interior );
      SPDLOG_DEBUG( "University utility room at ({}, {}) interior {}x{}", interior.position.x, interior.position.y, size->x, size->y );
      continue;
    }
    m_main_rooms.emplace_back( interior, *type );
    switch ( *type )
    {
      case Cmp::University::LeverPath::Group::WIRES:
        add_room<Cmp::University::ElectricalLab>( interior );
        break;
      case Cmp::University::LeverPath::Group::PIPES:
        add_room<Cmp::University::MechanicalLab>( interior );
        break;
      case Cmp::University::LeverPath::Group::ADMIN:
        add_room<Cmp::University::AdminOffice>( interior );
        break;
    }
    ++counts.at( turn % counts.size() );
    ++turn;
    SPDLOG_DEBUG( "University main room at ({}, {}) interior {}x{}", interior.position.x, interior.position.y, size->x, size->y );
  }
}

std::optional<sf::IntRect> UniversityBuildingGenerator::largest_empty_rect() const
{
  // the largest rectangle in a histogram, row by row: heights[x] is the run of free cells ending at this row in column x
  auto is_free = [&]( sf::Vector2i cell ) { return get_cell( cell ) == CellKind::EMPTY and is_carvable( cell ); };
  std::vector<int> heights( static_cast<std::size_t>( m_map_size.x ) + 1, 0 );
  std::optional<sf::IntRect> best;
  int best_area = 0;
  std::vector<int> stack;
  for ( int y = 0; y < m_map_size.y; ++y )
  {
    for ( int x = 0; x < m_map_size.x; ++x )
    {
      auto &h = heights.at( static_cast<std::size_t>( x ) );
      h = is_free( { x, y } ) ? h + 1 : 0;
    }
    // the sentinel column (height 0) at the end flushes the stack
    stack.clear();
    for ( int x = 0; x <= m_map_size.x; ++x )
    {
      const int h = heights.at( static_cast<std::size_t>( x ) );
      while ( not stack.empty() and heights.at( static_cast<std::size_t>( stack.back() ) ) >= h )
      {
        const int top_h = heights.at( static_cast<std::size_t>( stack.back() ) );
        stack.pop_back();
        const int left = stack.empty() ? 0 : stack.back() + 1;
        const int width = x - left;
        if ( top_h * width > best_area )
        {
          best_area = top_h * width;
          best = sf::IntRect{ { left, y - top_h + 1 }, { width, top_h } };
        }
      }
      stack.push_back( x );
    }
  }
  return best;
}

std::optional<sf::Vector2i> UniversityBuildingGenerator::roll_main_size( sf::Vector2i space, int min_area, int max_area )
{
  constexpr int kTries = 16;
  for ( int i = 0; i < kTries; ++i )
  {
    // min_area <= iw * ih <= max_area, within the space and the side ratio
    const int iw_max = std::min( space.x, max_area / kMinInteriorSide );
    if ( iw_max < kMinInteriorSide ) return std::nullopt;
    const int iw = roll( kMinInteriorSide, iw_max );
    const int ih_min = std::max( { kMinInteriorSide, ( min_area + iw - 1 ) / iw, ( iw + kMaxInteriorSideRatio - 1 ) / kMaxInteriorSideRatio } );
    const int ih_max = std::min( { space.y, max_area / iw, iw * kMaxInteriorSideRatio } );
    if ( ih_min > ih_max ) continue;
    const sf::Vector2i size{ iw, roll( ih_min, ih_max ) };
    if ( is_allowed_interior( size, min_area ) ) return size;
  }
  return std::nullopt;
}

void UniversityBuildingGenerator::wall_in( const sf::IntRect &cells )
{
  for ( const sf::Vector2i cell : Utils::Grid::cells( cells ) )
  {
    if ( in_bounds( cell ) and get_cell( cell ) == CellKind::EMPTY ) set_cell( cell, CellKind::FILL );
  }
}

void UniversityBuildingGenerator::wall_leftovers()
{
  // the empty space outside the building (reached from the map edge without crossing a wall) stays as it is; the rest,
  // too small or past the room counts, is walled in so it reads as solid rather than as a hole in the floor
  std::vector<bool> outside( m_mask.size(), false );
  auto is_empty = [&]( sf::Vector2i c ) { return get_cell( c ) == CellKind::EMPTY; };
  for ( const sf::Vector2i cell : Utils::Grid::cells( m_map_size ) )
  {
    const bool on_edge = ( cell.x == 0 ) or ( cell.y == 0 ) or ( cell.x == m_map_size.x - 1 ) or ( cell.y == m_map_size.y - 1 );
    if ( on_edge and is_empty( cell ) and not outside.at( cell_index( cell ) ) ) Utils::Grid::flood_fill( cell, m_map_size, outside, is_empty );
  }
  for ( const sf::Vector2i cell : Utils::Grid::cells( m_map_size ) )
  {
    if ( is_empty( cell ) and not outside.at( cell_index( cell ) ) ) set_cell( cell, CellKind::FILL );
  }
}

std::size_t UniversityBuildingGenerator::add_corridor_blocks()
{
  auto is_corridor = [&]( sf::Vector2i c ) { return get_cell( c ) == CellKind::CORRIDOR; };
  std::size_t corridor_cells = 0;
  unsigned int region = 0;
  std::vector<bool> grouped( m_mask.size(), false );
  for ( const sf::Vector2i seed : Utils::Grid::cells( m_map_size ) )
  {
    if ( not is_corridor( seed ) or grouped.at( cell_index( seed ) ) ) continue;
    for ( const auto &cell : Utils::Grid::flood_fill( seed, m_map_size, grouped, is_corridor ) )
    {
      const auto block_entt = reg().create();
      reg().emplace<Cmp::University::CorridorBlock>( block_entt, cell, region );
      add_to_building_grid( block_entt, cell );
      ++corridor_cells;
    }
    ++region;
  }
  // the room links are regions of their own, joined to the rest through the rooms
  SPDLOG_DEBUG( "University corridors: {} regions", region );
  return corridor_cells;
}

std::optional<UniversityBuildingGenerator::DoorRun>
UniversityBuildingGenerator::door_run( const sf::IntRect &interior, sf::Vector2i outward, std::size_t room_id ) const
{
  // the wall cells along this side (the corners excluded), in order
  const sf::IntRect side = Utils::Grid::beyond_rect( interior, outward, 1 );
  const sf::Vector2i along = outward.x == 0 ? sf::Vector2i{ 1, 0 } : sf::Vector2i{ 0, 1 };
  const int length = outward.x == 0 ? side.size.x : side.size.y;

  // what lies past a wall cell: a corridor (rank 0), an earlier room (1) or a later one (2), with the room's id
  struct Beyond
  {
    int rank;
    std::size_t room;
    bool operator==( const Beyond & ) const = default;
  };
  auto beyond = [&]( sf::Vector2i wall ) -> std::optional<Beyond>
  {
    const sf::Vector2i out = wall + outward;
    if ( not in_bounds( wall ) or not in_bounds( out ) ) return std::nullopt;
    const CellKind kind = get_cell( wall );
    if ( not is_wall( kind ) and kind != CellKind::DOOR ) return std::nullopt;
    if ( get_cell( out ) == CellKind::CORRIDOR ) return Beyond{ 0, kNoRoom };
    if ( get_cell( out ) != CellKind::ROOM ) return std::nullopt;
    const std::size_t other = m_room_ids.at( cell_index( out ) );
    return Beyond{ other < room_id ? 1 : 2, other };
  };

  std::optional<DoorRun> best;
  int best_rank = std::numeric_limits<int>::max();
  int best_len = 0;
  int i = 0;
  while ( i < length )
  {
    const auto first = beyond( side.position + along * i );
    if ( not first )
    {
      ++i;
      continue;
    }
    // a run: the cells in a row with the same neighbour past them
    int end = i + 1;
    while ( end < length and beyond( side.position + along * end ) == first )
    {
      ++end;
    }
    const int len = end - i;
    if ( first->rank < best_rank or ( first->rank == best_rank and len > best_len ) )
    {
      bool has_door = false;
      for ( int j = i; j < end; ++j )
      {
        has_door = has_door or get_cell( side.position + along * j ) == CellKind::DOOR;
      }
      best = DoorRun{
          .cell = side.position + along * ( i + ( ( len - 1 ) / 2 ) ),
          .has_door = has_door,
      };
      best_rank = first->rank;
      best_len = len;
    }
    i = end;
  }
  return best;
}

std::size_t UniversityBuildingGenerator::add_room_doors()
{
  // the rooms in creation (id) order, so a seeded run opens and closes the same doors, and a room's earlier neighbours
  // have their doors first
  std::size_t door_count = 0;
  for ( std::size_t id = 0; id < m_room_entts.size(); ++id )
  {
    const sf::IntRect interior = reg().get<Cmp::University::Room>( m_room_entts.at( id ) );
    for ( const Utils::Cardinal side : Utils::Cardinal() )
    {
      const sf::Vector2i outward = side.step();
      const auto run = door_run( interior, outward, id );
      // a room on the other side may have put a door in this wall already
      if ( not run or run->has_door ) continue;
      add_door( id, run->cell, outward );
      ++door_count;
    }
  }
  return door_count;
}

void UniversityBuildingGenerator::add_door( std::size_t room_id, sf::Vector2i cell, sf::Vector2i outward )
{
  set_cell( cell, CellKind::DOOR );
  const Cmp::University::StructureBase::Doorway door{
      .cells = sf::IntRect{ cell, { 1, 1 } },
      .outward = outward,
  };
  reg().get<Cmp::University::Room>( m_room_entts.at( room_id ) ).doorways.push_back( door );
  // the room on the other side shares the doorway
  const sf::Vector2i out = cell + outward;
  if ( in_bounds( out ) and get_cell( out ) == CellKind::ROOM )
  {
    reg()
        .get<Cmp::University::Room>( m_room_entts.at( m_room_ids.at( cell_index( out ) ) ) )
        .doorways.push_back( Cmp::University::StructureBase::Doorway{
            .cells = door.cells,
            .outward = -outward,
        } );
  }
  // by the wall of the room the doorway is in
  const std::string_view sprite_type = Cmp::University::ObjectiveDoor::sprite_for( outward );
  Factory::University::create_door( reg(), cell, world_tile_at( cell ), sprite_type, roll( 0, 1 ) == 0, m_reserved_sm.lock() );
}

std::size_t UniversityBuildingGenerator::link_rooms()
{
  const int max_length = std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversityRoomLinkMaxLength>( reg() ).get_value() );
  if ( max_length == 0 ) return 0;

  // a cell a link may run through: leftover fill with no floor around it, so the link keeps a wall on every side
  auto linkable = [&]( sf::Vector2i cell )
  {
    if ( not in_bounds( cell ) or not is_carvable( cell ) or get_cell( cell ) != CellKind::FILL ) return false;
    return std::ranges::none_of(
        Utils::Compass::all(),
        [&]( Utils::Compass d ) { return in_bounds( cell + d.step() ) and is_floor( get_cell( cell + d.step() ) ); }
    );
  };
  auto interior_of = [&]( std::size_t id ) -> sf::IntRect { return reg().get<Cmp::University::Room>( m_room_entts.at( id ) ); };
  auto side_has_door = [&]( const sf::IntRect &interior, sf::Vector2i outward )
  {
    return std::ranges::any_of(
        Utils::Grid::cells( Utils::Grid::beyond_rect( interior, outward, 1 ) ),
        [&]( sf::Vector2i cell ) { return in_bounds( cell ) and get_cell( cell ) == CellKind::DOOR; }
    );
  };

  // the far end of a link: the last path cell, the wall cell past it that becomes a door, and that room
  struct Goal
  {
    sf::Vector2i cell;
    sf::Vector2i wall;
    sf::Vector2i outward;
    std::size_t room;
  };
  // the other room whose doorless side lies one wall cell past `cell`, if any
  auto goal_at = [&]( sf::Vector2i cell, std::size_t from_room ) -> std::optional<Goal>
  {
    for ( const Utils::Cardinal dir : Utils::Cardinal() )
    {
      const sf::Vector2i d = dir.step();
      const sf::Vector2i wall = cell + d;
      const sf::Vector2i inside = wall + d;
      if ( not in_bounds( inside ) or not is_wall( get_cell( wall ) ) or get_cell( inside ) != CellKind::ROOM ) continue;
      const std::size_t other = m_room_ids.at( cell_index( inside ) );
      if ( other == from_room or side_has_door( interior_of( other ), -d ) ) continue;
      return Goal{
          .cell = cell,
          .wall = wall,
          .outward = -d,
          .room = other,
      };
    }
    return std::nullopt;
  };

  constexpr std::size_t kNone = std::numeric_limits<std::size_t>::max();
  const int w = m_corridor_width;
  std::size_t link_count = 0;
  for ( std::size_t id = 0; id < m_room_entts.size(); ++id )
  {
    const sf::IntRect interior = interior_of( id );
    for ( const Utils::Cardinal side : Utils::Cardinal() )
    {
      const sf::Vector2i outward = side.step();
      if ( side_has_door( interior, outward ) ) continue;

      // the wall cells of this side with fill a link can start in past them, nearest the side's centre first, so a tie
      // puts the door nearer the centre
      const sf::IntRect side_cells = Utils::Grid::beyond_rect( interior, outward, 1 );
      const sf::Vector2i centre = side_cells.position + ( side_cells.size - sf::Vector2i{ 1, 1 } ) / 2;
      std::vector<sf::Vector2i> walls;
      for ( const sf::Vector2i wall : Utils::Grid::cells( side_cells ) )
      {
        if ( in_bounds( wall ) and is_wall( get_cell( wall ) ) and linkable( wall + outward ) ) walls.push_back( wall );
      }
      if ( walls.empty() ) continue;
      std::ranges::stable_sort( walls, {}, [&]( sf::Vector2i wall ) { return Utils::Maths::getManhattanDistance( wall, centre ); } );

      // breadth first through the fill, a corridor-wide block at a time (by its top-left cell), from every block just
      // past a start wall to the nearest one next to another room's doorless side
      auto block_at = [&]( sf::Vector2i anchor ) { return sf::IntRect{ anchor, { w, w } }; };
      auto block_ok = [&]( sf::Vector2i anchor ) { return std::ranges::all_of( Utils::Grid::cells( block_at( anchor ) ), linkable ); };
      std::vector<int> dist( m_mask.size(), 0 );
      std::vector<std::size_t> prev( m_mask.size(), kNone );
      std::vector<std::size_t> start_wall( m_mask.size(), kNone );
      std::deque<sf::Vector2i> open;
      for ( const sf::Vector2i wall : walls )
      {
        // the blocks holding the cell past the wall, lying wholly beyond the wall
        const sf::Vector2i start = wall + outward;
        for ( int k = 0; k < w; ++k )
        {
          sf::Vector2i anchor = start;
          if ( outward.x == 0 )
          {
            anchor.x -= k;
            if ( outward.y < 0 ) anchor.y -= w - 1;
          }
          else
          {
            anchor.y -= k;
            if ( outward.x < 0 ) anchor.x -= w - 1;
          }
          if ( not in_bounds( anchor ) or dist.at( cell_index( anchor ) ) != 0 or not block_ok( anchor ) ) continue;
          dist.at( cell_index( anchor ) ) = 1;
          start_wall.at( cell_index( anchor ) ) = cell_index( wall );
          open.push_back( anchor );
        }
      }
      std::optional<Goal> goal;
      sf::Vector2i goal_anchor;
      while ( not open.empty() and not goal )
      {
        const sf::Vector2i anchor = open.front();
        open.pop_front();
        for ( const sf::Vector2i cell : Utils::Grid::cells( block_at( anchor ) ) )
        {
          goal = goal_at( cell, id );
          if ( goal ) break;
        }
        if ( goal )
        {
          goal_anchor = anchor;
          break;
        }
        if ( dist.at( cell_index( anchor ) ) >= max_length ) continue;
        for ( const Utils::Cardinal dir : Utils::Cardinal() )
        {
          const sf::Vector2i next = anchor + dir.step();
          if ( not in_bounds( next ) or dist.at( cell_index( next ) ) != 0 or not block_ok( next ) ) continue;
          dist.at( cell_index( next ) ) = dist.at( cell_index( anchor ) ) + 1;
          prev.at( cell_index( next ) ) = cell_index( anchor );
          open.push_back( next );
        }
      }
      if ( not goal ) continue;

      // carve the path's blocks back to its start, then a door at each end
      auto anchor_of = [&]( std::size_t idx )
      { return sf::Vector2i{ static_cast<int>( idx ) % m_map_size.x, static_cast<int>( idx ) / m_map_size.x }; };
      std::size_t idx = cell_index( goal_anchor );
      while ( true )
      {
        for ( const sf::Vector2i cell : Utils::Grid::cells( block_at( anchor_of( idx ) ) ) )
        {
          set_cell( cell, CellKind::CORRIDOR );
        }
        if ( prev.at( idx ) == kNone ) break;
        idx = prev.at( idx );
      }
      add_door( id, anchor_of( start_wall.at( idx ) ), outward );
      add_door( goal->room, goal->wall, goal->outward );
      ++link_count;
      SPDLOG_DEBUG( "University room link from room {} to room {}, {} steps", id, goal->room, dist.at( cell_index( goal_anchor ) ) );
    }
  }
  return link_count;
}

std::size_t UniversityBuildingGenerator::add_secret_passages()
{
  const int max_count = std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversitySecretPassageMaxCount>( reg() ).get_value() );
  const int max_length = std::max( 1, Sys::PersistSystem::get<Cmp::Persist::UniversitySecretPassageMaxLength>( reg() ).get_value() );
  if ( max_count == 0 ) return 0;
  const int w = m_corridor_width;

  // a cell the passage floor may take: fill with no floor around it, so the passage keeps a wall on every side
  auto linkable = [&]( sf::Vector2i cell )
  {
    if ( not in_bounds( cell ) or not is_carvable( cell ) or get_cell( cell ) != CellKind::FILL ) return false;
    return std::ranges::none_of(
        Utils::Compass::all(),
        [&]( Utils::Compass d ) { return in_bounds( cell + d.step() ) and is_floor( get_cell( cell + d.step() ) ); }
    );
  };
  // a door stretch: corridor wall, with the corridor just past it (`out`, away from the passage), and wall either side
  // of it along the corridor, so the door stands within the wall rather than at a corner or beside a room doorway
  auto door_ok = [&]( const sf::IntRect &strip, sf::Vector2i out, sf::Vector2i across )
  {
    for ( const sf::Vector2i cell : Utils::Grid::cells( strip ) )
    {
      if ( not in_bounds( cell ) or not in_bounds( cell + out ) ) return false;
      if ( get_cell( cell ) != CellKind::WALL or get_cell( cell + out ) != CellKind::CORRIDOR ) return false;
    }
    for ( const sf::Vector2i side : { strip.position - across, strip.position + ( across * w ) } )
    {
      if ( not in_bounds( side ) or not is_wall( get_cell( side ) ) ) return false;
    }
    return true;
  };

  // every passage that fits, from its north or west door
  std::vector<PlannedPassage> candidates;
  for ( const bool vertical : { true, false } )
  {
    const sf::Vector2i along = vertical ? sf::Vector2i{ 0, 1 } : sf::Vector2i{ 1, 0 };
    const sf::Vector2i across = vertical ? sf::Vector2i{ 1, 0 } : sf::Vector2i{ 0, 1 };
    // a corridor-wide row of cells across the passage
    auto strip_at = [&]( sf::Vector2i origin ) { return sf::IntRect{ origin, vertical ? sf::Vector2i{ w, 1 } : sf::Vector2i{ 1, w } }; };
    for ( const sf::Vector2i origin : Utils::Grid::cells( m_map_size ) )
    {
      const sf::IntRect start = strip_at( origin );
      if ( not door_ok( start, -along, across ) ) continue;
      int length = 0;
      while ( length < max_length and std::ranges::all_of( Utils::Grid::cells( strip_at( origin + ( along * ( length + 1 ) ) ) ), linkable ) )
      {
        ++length;
      }
      if ( length == 0 ) continue;
      const sf::IntRect finish = strip_at( origin + ( along * ( length + 1 ) ) );
      if ( not door_ok( finish, along, across ) ) continue;
      candidates.push_back( PlannedPassage{
          .interior = sf::IntRect{ origin + along, vertical ? sf::Vector2i{ w, length } : sf::Vector2i{ length, w } },
          .ends = { start, finish },
      } );
    }
  }

  // from the north or west door to the far side of the other
  auto bounds_of = [&]( const PlannedPassage &passage )
  {
    const sf::IntRect &first = passage.ends.front();
    const sf::IntRect &last = passage.ends.back();
    return sf::IntRect{ first.position, last.position + last.size - first.position };
  };

  // one passage per region at most: the map is split into max_count regions of about the same size and shape, in rows of
  // as near square regions as fit, and each candidate belongs to the region holding its centre
  const int region_rows = std::clamp(
      static_cast<int>( std::lround( std::sqrt( static_cast<double>( max_count ) * m_map_size.y / std::max( 1, m_map_size.x ) ) ) ),
      1,
      max_count
  );
  // the first region of each row, and the count in it: the rows share the regions out as evenly as they can
  std::vector<int> row_first( static_cast<std::size_t>( region_rows ) + 1, 0 );
  for ( int r = 0; r < region_rows; ++r )
  {
    const int in_row = ( max_count / region_rows ) + ( r < max_count % region_rows ? 1 : 0 );
    row_first.at( static_cast<std::size_t>( r ) + 1 ) = row_first.at( static_cast<std::size_t>( r ) ) + in_row;
  }
  auto region_of = [&]( const PlannedPassage &passage )
  {
    const sf::IntRect bounds = bounds_of( passage );
    const sf::Vector2i centre = bounds.position + ( bounds.size / 2 );
    const int row = std::clamp( centre.y * region_rows / m_map_size.y, 0, region_rows - 1 );
    const int first = row_first.at( static_cast<std::size_t>( row ) );
    const int in_row = row_first.at( static_cast<std::size_t>( row ) + 1 ) - first;
    return static_cast<std::size_t>( first + std::clamp( centre.x * in_row / m_map_size.x, 0, in_row - 1 ) );
  };
  std::vector<std::vector<std::size_t>> by_region( static_cast<std::size_t>( max_count ) );
  for ( std::size_t i = 0; i < candidates.size(); ++i )
  {
    by_region.at( region_of( candidates.at( i ) ) ).push_back( i );
  }

  // the regions in random order, each taking a random candidate of its own that keeps kSecretPassageGap cells of wall from
  // the passages already placed, across a region border too
  std::vector<std::size_t> regions( by_region.size() );
  std::iota( regions.begin(), regions.end(), std::size_t{ 0 } );
  std::ranges::shuffle( regions, m_rng );
  std::vector<bool> taken( m_mask.size(), false );
  std::size_t regions_with_candidates = 0;
  for ( const std::size_t region : regions )
  {
    auto &members = by_region.at( region );
    if ( members.empty() ) continue;
    ++regions_with_candidates;
    std::ranges::shuffle( members, m_rng );
    const auto fits = [&]( std::size_t i )
    {
      return std::ranges::none_of(
          Utils::Grid::cells( Utils::Grid::expanded( bounds_of( candidates.at( i ) ), kSecretPassageGap ) ),
          [&]( sf::Vector2i c ) { return in_bounds( c ) and taken.at( cell_index( c ) ); }
      );
    };
    const auto it = std::ranges::find_if( members, fits );
    if ( it == members.end() ) continue;
    const PlannedPassage &candidate = candidates.at( *it );

    for ( const sf::Vector2i cell : Utils::Grid::cells( bounds_of( candidate ) ) )
    {
      taken.at( cell_index( cell ) ) = true;
    }
    for ( const sf::Vector2i cell : Utils::Grid::cells( candidate.interior ) )
    {
      set_cell( cell, CellKind::PASSAGE );
    }
    for ( const auto &end : candidate.ends )
    {
      for ( const sf::Vector2i cell : Utils::Grid::cells( end ) )
      {
        set_cell( cell, CellKind::SECRET );
      }
    }
    m_secret_passages.push_back( candidate );
    SPDLOG_DEBUG(
        "University secret passage at ({}, {}) interior {}x{}",
        candidate.interior.position.x,
        candidate.interior.position.y,
        candidate.interior.size.x,
        candidate.interior.size.y
    );
  }
  SPDLOG_INFO(
      "University secret passages: {} of {} regions got one ({} had a candidate, {} candidates in all)",
      m_secret_passages.size(),
      max_count,
      regions_with_candidates,
      candidates.size()
  );
  return m_secret_passages.size();
}

void UniversityBuildingGenerator::build_wall_entities()
{
  const Sprites::SpriteSheet &ss_main = Sys::SpriteStore::instance().get( "sprite.university.building.wall.main" );
  const Sprites::SpriteSheet &ss_cap = Sys::SpriteStore::instance().get( "sprite.university.building.wall.cap" );
  const Sprites::SpriteSheet &ss_secret_main = Sys::SpriteStore::instance().get( "sprite.university.building.secret.main" );
  const Sprites::SpriteSheet &ss_secret_cap = Sys::SpriteStore::instance().get( "sprite.university.building.secret.cap" );
  const auto reserved_sm = m_reserved_sm.lock();

  // per secret passage door cell: its passage and end. The passages' walls are gathered as they are built
  std::unordered_map<std::size_t, std::pair<std::size_t, std::size_t>> door_of;
  std::vector<std::array<Factory::University::SecretPassageEnd, 2>> passage_ends( m_secret_passages.size() );
  for ( std::size_t p = 0; p < m_secret_passages.size(); ++p )
  {
    for ( std::size_t e = 0; e < m_secret_passages.at( p ).ends.size(); ++e )
    {
      passage_ends.at( p ).at( e ).cells = m_secret_passages.at( p ).ends.at( e );
      for ( const sf::Vector2i cell : Utils::Grid::cells( m_secret_passages.at( p ).ends.at( e ) ) )
      {
        door_of.emplace( cell_index( cell ), std::pair{ p, e } );
      }
    }
  }

  // fill with walls all round never borders the floor: it is left blank (see is_hidden_fill()), rather than drawn as a
  // wall and a cap sprite per cell
  auto walled = [&]( sf::Vector2i cell ) { return not in_bounds( cell ) or is_wall( get_cell( cell ) ) or get_cell( cell ) == CellKind::BOUNDARY; };
  m_hidden_fill.assign( m_mask.size(), false );
  for ( const sf::Vector2i cell : Utils::Grid::cells( m_map_size ) )
  {
    m_hidden_fill.at( cell_index( cell )
    ) = get_cell( cell ) == CellKind::FILL and
        std::ranges::all_of( Utils::Compass::all(), [&]( Utils::Compass d ) { return walled( cell + d.step() ); } );
  }

  [[maybe_unused]] int wall_count = 0;
  [[maybe_unused]] int hidden_count = 0;
  for ( const sf::Vector2i cell : Utils::Grid::cells( m_map_size ) )
  {
    if ( not is_wall( get_cell( cell ) ) ) continue;
    if ( is_hidden_fill( cell ) )
    {
      // still blocking, but with no sprite of its own
      const auto tile_entt = world_tile_at( cell );
      const Cmp::Position tile_pos_cmp = reg().get<Cmp::Position>( tile_entt );
      Factory::Obstacle::add_obstacle( reg(), tile_entt );
      reg().emplace_or_replace<Cmp::Player::NoPath>( tile_entt );
      reg().emplace_or_replace<Cmp::University::Wall>( tile_entt );
      if ( reserved_sm ) reserved_sm->insert( tile_entt, tile_pos_cmp );
      add_to_building_grid( tile_entt, cell );

      ++hidden_count;
      continue;
    }

    // a secret passage door is built as a wall with its own sprites. Like any wall, the one below it draws its cap over it
    const bool secret = get_cell( cell ) == CellKind::SECRET;
    const auto [wall_entt, cap_entt] = Factory::Obstacle::add_building_wall(
        reg(),
        reserved_sm.get(),
        world_tile_at( cell ),
        secret ? ss_secret_main : ss_main,
        secret ? ss_secret_cap : ss_cap
    );
    // so Watchman searchlights can't see through them, see Utils::Sight
    reg().emplace_or_replace<Cmp::University::Wall>( wall_entt );
    reg().emplace_or_replace<Cmp::University::WallCap>( cap_entt );
    add_to_building_grid( wall_entt, cell );
    // at its Position, its wall's cell: Utils::University::has_cap_at() looks for it a cell below where it is drawn
    add_to_building_grid( cap_entt, cell );
    if ( secret )
    {
      const auto [passage, end] = door_of.at( cell_index( cell ) );
      passage_ends.at( passage ).at( end ).doors.push_back( wall_entt );
    }
    ++wall_count;
  }

  // the passage is the structure at its floor and door cells, so its floor is laid under the doors too
  for ( std::size_t p = 0; p < m_secret_passages.size(); ++p )
  {
    const auto &planned = m_secret_passages.at( p );
    const auto passage_entt = Factory::University::create_secret_passage( reg(), planned.interior, passage_ends.at( p ) );
    for ( const sf::IntRect &cells : { planned.interior, planned.ends.front(), planned.ends.back() } )
    {
      for ( const sf::Vector2i cell : Utils::Grid::cells( cells ) )
      {
        add_to_building_grid( passage_entt, cell );
      }
    }
  }
  SPDLOG_DEBUG( "University building: {} wall cells, {} hidden fill cells", wall_count, hidden_count );
}

bool UniversityBuildingGenerator::is_hidden_fill( sf::Vector2i cell ) const
{
  return in_bounds( cell ) and cell_index( cell ) < m_hidden_fill.size() and m_hidden_fill.at( cell_index( cell ) );
}

void UniversityBuildingGenerator::add_to_building_grid( entt::entity e, sf::Vector2i cell )
{
  const auto building_sm = m_building_sm.lock();
  if ( building_sm ) building_sm->insert( e, Cmp::Position( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF ) );
}

std::vector<bool> UniversityBuildingGenerator::reachable_from_spawn() const
{
  std::vector<bool> reached( m_mask.size(), false );
  const sf::Vector2i start = m_spawn_cells.position + ( m_spawn_cells.size / 2 );
  if ( not in_bounds( start ) or not is_floor( get_cell( start ) ) ) return reached;
  Utils::Grid::flood_fill( start, m_map_size, reached, [&]( sf::Vector2i c ) { return is_floor( get_cell( c ) ); } );
  return reached;
}

UniversityLeverRouter::Candidates UniversityBuildingGenerator::lever_candidates( std::vector<bool> &floor, const sf::IntRect &central_door )
{
  const std::vector<bool> reached = reachable_from_spawn();
  // the cells of `fl` reached from the central door
  auto from_central_door = [&]( const std::vector<bool> &fl )
  {
    std::vector<bool> on( m_mask.size(), false );
    for ( const sf::Vector2i seed : Utils::Grid::cells( central_door ) )
    {
      if ( in_bounds( seed ) and fl.at( cell_index( seed ) ) and not on.at( cell_index( seed ) ) )
      {
        Utils::Grid::flood_fill( seed, m_map_size, on, [&]( sf::Vector2i c ) { return fl.at( cell_index( c ) ); } );
      }
    }
    return on;
  };
  // the main corridors the lines run on: not the room links, which only join rooms to each other
  const std::vector<bool> network = from_central_door( floor );
  // per room id: whether it is a main room, which no other room's line may pass through
  std::vector<bool> is_main_room( m_room_count, false );
  for ( const auto &[interior, type] : m_main_rooms )
  {
    is_main_room.at( m_room_ids.at( cell_index( interior.position ) ) ) = true;
  }

  // the lever or chest, and the spur to it, of each main room, by lever path group
  std::array<std::vector<std::pair<sf::Vector2i, std::vector<sf::Vector2i>>>, UniversityLeverRouter::kMaxGroups> picks;
  for ( const auto &[interior, type] : m_main_rooms )
  {
    const std::size_t room_id = m_room_ids.at( cell_index( interior.position ) );
    const auto &room = reg().get<Cmp::University::Room>( m_room_entts.at( room_id ) );
    // the cells just inside the room's doorways, kept free so a lever or chest never blocks the way in
    std::vector<sf::Vector2i> inside_doors;
    for ( const auto &door : room.doorways )
    {
      for ( const sf::Vector2i cell : Utils::Grid::cells( door.cells ) )
      {
        inside_doors.push_back( cell - door.outward );
      }
    }
    // best with only the room's own floor around it, so it can't split the room; else against a wall
    std::vector<sf::Vector2i> clear_cells;
    std::vector<sf::Vector2i> edge_cells;
    for ( const sf::Vector2i cell : Utils::Grid::cells( interior ) )
    {
      // the wall caps (and the apparatus) are placed by now
      if ( not reached.at( cell_index( cell ) ) or is_area_blocked( sf::IntRect{ cell, { 1, 1 } } ) ) continue;
      const bool clear = std::ranges::all_of( Utils::Compass::all(), [&]( Utils::Compass d ) { return interior.contains( cell + d.step() ); } );
      if ( clear ) { clear_cells.push_back( cell ); }
      else if ( std::ranges::find( inside_doors, cell ) == inside_doors.end() ) { edge_cells.push_back( cell ); }
    }
    // the room's doorways onto the main corridors: its lines come in through one of them
    std::vector<Cmp::University::StructureBase::Doorway> corridor_doors;
    for ( const auto &door : room.doorways )
    {
      const sf::Vector2i outside = door.cells.position + door.outward;
      if ( in_bounds( outside ) and network.at( cell_index( outside ) ) ) corridor_doors.push_back( door );
    }

    // the spur to a cell: in through the corridor door nearest it, straight on to its row or column, then across
    auto spur_to = [&]( sf::Vector2i target )
    {
      const Cmp::University::StructureBase::Doorway door = *std::ranges::min_element(
          corridor_doors,
          {},
          [&]( const Cmp::University::StructureBase::Doorway &d ) { return Utils::Maths::getManhattanDistance( d.cells.position, target ); }
      );
      std::vector<sf::Vector2i> spur{ door.cells.position };
      sf::Vector2i cell = door.cells.position - door.outward;
      spur.push_back( cell );
      auto walk = [&]( int sf::Vector2i::*axis )
      {
        while ( cell.*axis != target.*axis )
        {
          cell.*axis += target.*axis > cell.*axis ? 1 : -1;
          spur.push_back( cell );
        }
      };
      if ( door.outward.x == 0 )
      {
        walk( &sf::Vector2i::y );
        walk( &sf::Vector2i::x );
      }
      else
      {
        walk( &sf::Vector2i::x );
        walk( &sf::Vector2i::y );
      }
      return spur;
    };

    // without a door onto the main corridors: the shortest way out to them through room links, doors and utility
    // rooms, never another main room or across an apparatus
    auto passable = [&]( sf::Vector2i c )
    {
      if ( not is_floor( get_cell( c ) ) ) return false;
      const std::size_t id = m_room_ids.at( cell_index( c ) );
      if ( id == kNoRoom ) return true;
      if ( id != room_id and is_main_room.at( id ) ) return false;
      const auto &apparatus = m_apparatus.at( id );
      return not apparatus or not apparatus->cells.contains( c );
    };
    auto spur_for = [&]( sf::Vector2i target )
    {
      if ( not corridor_doors.empty() ) return spur_to( target );
      return Utils::Grid::shortest_path( target, m_map_size, passable, [&]( sf::Vector2i c ) { return network.at( cell_index( c ) ); } );
    };

    // those of `from` with a spur, and with an apparatus: `gap` cells or more away from it, with a spur that doesn't cross it
    const auto &apparatus = m_apparatus.at( room_id );
    auto keep_clear_of = [&]( const std::vector<sf::Vector2i> &from, int gap )
    {
      std::vector<sf::Vector2i> kept;
      for ( const sf::Vector2i cell : from )
      {
        if ( apparatus and Utils::Grid::expanded( apparatus->cells, gap ).contains( cell ) ) continue;
        const std::vector<sf::Vector2i> spur = spur_for( cell );
        if ( spur.empty() ) continue;
        if ( apparatus and std::ranges::any_of( spur, [&]( sf::Vector2i c ) { return apparatus->cells.contains( c ); } ) ) continue;
        kept.push_back( cell );
      }
      return kept;
    };
    // an admin office's chest stands on the room edge, as its passage key chests do (see place_room_storage())
    const bool admin = type == Cmp::University::LeverPath::Group::ADMIN;
    std::vector<sf::Vector2i> storage_cells;
    if ( admin and not room.doorways.empty() )
    {
      // the connectivity check floods from just inside a doorway, which the chest never takes
      const sf::Vector2i seed = room.doorways.front().cells.position - room.doorways.front().outward;
      for ( const sf::Vector2i cell : UniversityBuildingGenerator::edge_cells( interior ) )
      {
        if ( reached.at( cell_index( cell ) ) and can_place_storage( cell, interior, seed ) ) storage_cells.push_back( cell );
      }
    }
    using Tiers = std::vector<const std::vector<sf::Vector2i> *>;
    const Tiers tiers = admin ? Tiers{ &storage_cells } : Tiers{ &clear_cells, &edge_cells };
    std::vector<sf::Vector2i> cells;
    for ( const auto *tier : tiers )
    {
      cells = keep_clear_of( *tier, 1 );
      if ( cells.empty() and apparatus ) cells = keep_clear_of( *tier, 0 );
      if ( not cells.empty() ) break;
    }

    if ( cells.empty() )
    {
      if ( admin ? storage_cells.empty() : ( clear_cells.empty() and edge_cells.empty() ) )
      {
        SPDLOG_WARN( "University main room at ({}, {}) has no cell for a lever or chest", interior.position.x, interior.position.y );
      }
      else
      {
        SPDLOG_WARN(
            "University main room at ({}, {}) has no way in from the main corridors, directly or through utility rooms and links",
            interior.position.x,
            interior.position.y
        );
      }
      continue;
    }
    const sf::Vector2i target = cells.at( static_cast<std::size_t>( roll( 0, static_cast<int>( cells.size() ) - 1 ) ) );
    if ( corridor_doors.empty() )
    {
      SPDLOG_DEBUG( "University main room at ({}, {}) is reached through other rooms", interior.position.x, interior.position.y );
    }
    picks.at( static_cast<std::size_t>( type ) ).emplace_back( target, spur_for( target ) );
  }
  for ( const auto &group : picks )
  {
    for ( const auto &[target, spur] : group )
    {
      for ( const sf::Vector2i cell : spur )
      {
        floor.at( cell_index( cell ) ) = true;
        m_keep_clear.at( cell_index( cell ) ) = true;
      }
    }
  }

  // only the targets the lines can reach from the central door over the corridors
  const std::vector<bool> on_line = from_central_door( floor );
  UniversityLeverRouter::Candidates candidates;
  for ( std::size_t group = 0; group < picks.size(); ++group )
  {
    for ( const auto &[target, spur] : picks.at( group ) )
    {
      if ( on_line.at( cell_index( target ) ) ) { candidates.at( group ).push_back( target ); }
      else { SPDLOG_WARN( "University lever or chest at ({}, {}) can't be reached over the corridors", target.x, target.y ); }
    }
    std::ranges::shuffle( candidates.at( group ), m_rng );
  }
  return candidates;
}

std::size_t UniversityBuildingGenerator::place_apparatus()
{
  m_apparatus.assign( m_room_count, std::nullopt );
  const auto &store = Sys::ApparatusStore::instance();
  std::size_t placed = 0;
  for ( const auto &[interior, type] : m_main_rooms )
  {
    using Room = Cmp::University::ApparatusConfig::Room;
    std::optional<Room> room_type;
    if ( type == Cmp::University::LeverPath::Group::WIRES ) room_type = Room::ELECTRICAL;
    if ( type == Cmp::University::LeverPath::Group::PIPES ) room_type = Room::MECHANICAL;
    if ( not room_type ) continue;

    const std::size_t room_id = m_room_ids.at( cell_index( interior.position ) );
    auto keys = store.get_for_room( *room_type );
    std::ranges::shuffle( keys, m_rng );
    for ( const auto &key : keys )
    {
      const sf::Vector2i footprint = Sys::SpriteStore::instance().get( store.get( key ).sprite ).get_grid_size();
      // centred, with a free cell all round inside the room, so it never blocks a doorway or touches a wall
      if ( interior.size.x < footprint.x + 2 or interior.size.y < footprint.y + 2 ) continue;
      const sf::IntRect cells{ interior.position + ( ( interior.size - footprint ) / 2 ), footprint };
      if ( is_area_blocked( cells ) or std::ranges::any_of( Utils::Grid::cells( cells ), [&]( sf::Vector2i c ) { return is_capped( c ); } ) )
        continue;

      // the multiblock is built over the world tiles at its cells
      for ( const sf::Vector2i cell : Utils::Grid::cells( cells ) )
      {
        world_tile_at( cell );
      }
      const entt::entity apparatus_entt = Factory::University::create_apparatus(
          reg(),
          key,
          cells.position,
          m_room_entts.at( room_id ),
          m_reserved_sm.lock(),
          m_world_tile_sm.lock()
      );
      m_apparatus.at( room_id ) = PlacedApparatus{
          .cells = cells,
          .entity = apparatus_entt,
      };
      ++placed;
      SPDLOG_INFO( "University {} at ({}, {})", key, cells.position.x, cells.position.y );
      break;
    }
    if ( not m_apparatus.at( room_id ) )
    {
      SPDLOG_WARN( "No apparatus fits the university lab at ({}, {}): its lever only unlocks", interior.position.x, interior.position.y );
    }
  }
  return placed;
}

std::size_t UniversityBuildingGenerator::remove_unlevered_apparatus()
{
  std::size_t kept = 0;
  for ( auto &apparatus : m_apparatus )
  {
    if ( not apparatus ) continue;
    if ( reg().get<Cmp::University::Apparatus>( apparatus->entity ).lever != entt::null )
    {
      ++kept;
      continue;
    }
    SPDLOG_INFO( "University apparatus at ({}, {}) has no lever: removed", apparatus->cells.position.x, apparatus->cells.position.y );
    Factory::University::destroy_apparatus( reg(), apparatus->entity, m_reserved_sm.lock() );
    apparatus.reset();
  }
  return kept;
}

void UniversityBuildingGenerator::place_levers_and_doors()
{
  const auto doorways = objective_doorways();
  if ( doorways.empty() ) return;

  const sf::Vector2i spawn_centre = m_spawn_cells.position + ( m_spawn_cells.size / 2 );
  const Cmp::University::StructureBase::Doorway central = *std::ranges::min_element(
      doorways,
      {},
      [&]( const Cmp::University::StructureBase::Doorway &door ) { return Utils::Maths::getManhattanDistance( spawn_centre, door.cells.position ); }
  );

  UniversityLeverRouter::Map map{
      .size = m_map_size,
      .floor = std::vector<bool>( m_mask.size() ),
      .capped = std::vector<bool>( m_mask.size() ),
      .door = central.cells,
      .outward = central.outward,
  };
  // the lines keep to the corridors (and the doors onto them); lever_candidates() adds the spur into each target's room
  for ( const sf::Vector2i cell : Utils::Grid::cells( m_map_size ) )
  {
    const CellKind kind = get_cell( cell );
    bool corridor_door = false;
    if ( kind == CellKind::DOOR )
    {
      for ( const Utils::Cardinal dir : Utils::Cardinal() )
      {
        const sf::Vector2i next = cell + dir.step();
        corridor_door = corridor_door or ( in_bounds( next ) and get_cell( next ) == CellKind::CORRIDOR );
      }
    }
    map.floor.at( cell_index( cell ) ) = kind == CellKind::CORRIDOR or corridor_door;
    map.capped.at( cell_index( cell ) ) = is_capped( cell );
  }
  const UniversityLeverRouter::Candidates candidates = lever_candidates( map.floor, central.cells );
  std::size_t wanted = 0;
  for ( const auto &group : candidates )
  {
    wanted += group.size();
  }
  UniversityLeverRouter router( std::move( map ) );
  const auto groups = router.route( candidates );

  // per lever path group: the lines placed, against the rooms asked for, packed and with a lever or chest cell in reach
  std::array<std::size_t, UniversityLeverRouter::kMaxGroups> placed_per_group{};
  for ( const auto &group : groups )
  {
    placed_per_group.at( group.index ) = group.branches.size();
  }
  const int max_main = std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversityMainRoomMaxCount>( reg() ).get_value() );
  for ( const auto type : kMainRoomTypes )
  {
    const auto index = static_cast<std::size_t>( type );
    const auto rooms = std::ranges::count( m_main_rooms, type, &std::pair<sf::IntRect, Cmp::University::LeverPath::Group>::second );
    const std::string_view name = Cmp::University::LeverPath::group_name( type );
    SPDLOG_INFO(
        "University {} paths: {} of {} requested ({} rooms packed, {} with a reachable {} cell, {} only by crossing at a corner)",
        name,
        placed_per_group.at( index ),
        max_main,
        rooms,
        candidates.at( index ).size(),
        type == Cmp::University::LeverPath::Group::ADMIN ? "chest" : "lever",
        router.stats().rescued.at( index )
    );
  }
  SPDLOG_INFO(
      "University lever lines cross {} times, {} of them at a corner",
      router.stats().crossings,
      router.stats().corner_crossings
  );

  for ( const auto &failure : router.failures() )
  {
    SPDLOG_WARN(
        "University {} line to ({}, {}) didn't fit: {}",
        Cmp::University::LeverPath::group_name( static_cast<Cmp::University::LeverPath::Group>( failure.group ) ),
        failure.target.x,
        failure.target.y,
        UniversityLeverRouter::describe( failure.reason )
    );
  }

  if ( groups.empty() )
  {
    SPDLOG_WARN( "No university room for a lever or chest: the authored rooms are left unlocked" );
    return;
  }

  for ( const auto &door : doorways )
  {
    const bool is_central = door.cells == central.cells;
    // by the wall of the authored room the doorway is in
    const std::string_view sprite_type = Cmp::University::ObjectiveDoor::sprite_for( door.outward );
    const Sprites::SpriteSheet &ss_door = Sys::SpriteStore::instance().get( Sys::SpriteKey( sprite_type ) );
    for ( const sf::Vector2i cell : Utils::Grid::cells( door.cells ) )
    {
      reg().emplace_or_replace<Cmp::University::ObjectiveDoor>( add_blocking_tile( cell, ss_door, 0 ), is_central );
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
    reg().emplace<Cmp::ZOrderValue>( path_entt, Path::z_order( group, false ) );
    return path_entt;
  };

  const Sprites::SpriteSheet &ss_lever = Sys::SpriteStore::instance().get( "sprite.university.lever" );
  const Sprites::SpriteSheet &ss_chest = Sys::SpriteStore::instance().get( "sprite.university.chest" );
  const auto sparks_entt = reg().create();
  reg().emplace<Cmp::University::LeverPathSparks>( sparks_entt );
  reg().emplace<Cmp::ZOrderValue>( sparks_entt, Cmp::University::LeverPathSparks::kZOrder );
  std::size_t placed = 0;
  for ( const auto &group : groups )
  {
    // the group is the main room type its lines lead to
    const auto kind = static_cast<Path::Group>( group.index );
    const auto outline_entt = reg().create();
    reg().emplace<Cmp::University::LeverPathOutline>( outline_entt, Cmp::University::LeverPathOutline{ .group = kind } );
    reg().emplace<Cmp::ZOrderValue>( outline_entt, Cmp::University::LeverPathOutline::z_order( kind, false ) );
    std::vector<entt::entity> main_path_entts;
    for ( const auto &line : group.main_path )
    {
      main_path_entts.push_back( add_path( kind, line, entt::null ) );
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
        auto &lever_cmp = reg().emplace_or_replace<Cmp::University::Lever>( target_entt );
        if ( const auto &apparatus = m_apparatus.at( m_room_ids.at( cell_index( branch.target ) ) ) )
        {
          lever_cmp.apparatus = apparatus->entity;
          reg().get<Cmp::University::Apparatus>( apparatus->entity ).lever = target_entt;
        }
      }
      auto &branch_cmp = reg().get<Path>( add_path( kind, branch.line, target_entt ) );
      for ( const std::size_t piece : branch.main_path )
      {
        branch_cmp.main_path.push_back( main_path_entts.at( piece ) );
      }
      ++placed;
      SPDLOG_INFO( "University {} at ({}, {})", kind == Path::Group::ADMIN ? "chest" : "lever", branch.target.x, branch.target.y );
    }
  }
  if ( placed < wanted ) { SPDLOG_WARN( "Only {} of {} university main rooms got a lever or chest line that fits", placed, wanted ); }
}

std::vector<sf::Vector2i> UniversityBuildingGenerator::edge_cells( const sf::IntRect &interior )
{
  // the north row, and the west and east columns below it; the south row sits under the wall caps
  const int left = interior.position.x;
  const int right = interior.position.x + interior.size.x - 1;
  const int top = interior.position.y;
  const int bottom = interior.position.y + interior.size.y - 1;
  std::vector<sf::Vector2i> edge;
  for ( int x = left; x <= right; ++x )
  {
    edge.emplace_back( x, top );
  }
  for ( int y = top + 1; y < bottom; ++y )
  {
    edge.emplace_back( left, y );
    if ( right != left ) edge.emplace_back( right, y );
  }
  return edge;
}

bool UniversityBuildingGenerator::can_place_storage( sf::Vector2i cell, const sf::IntRect &interior, sf::Vector2i seed ) const
{
  if ( m_keep_clear.at( cell_index( cell ) ) or is_capped( cell ) or is_area_blocked( sf::IntRect{ cell, { 1, 1 } } ) ) return false;
  for ( const Utils::Cardinal dir : Utils::Cardinal() )
  {
    const sf::Vector2i next = cell + dir.step();
    if ( in_bounds( next ) and get_cell( next ) == CellKind::DOOR ) return false;
  }
  return is_interior_connected( interior, seed, cell );
}

std::pair<std::size_t, std::size_t> UniversityBuildingGenerator::place_room_storage()
{
  const int barrel_max = std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversityTntBarrelMaxCount>( reg() ).get_value() );
  const int key_chest_max = std::max( 0, Sys::PersistSystem::get<Cmp::Persist::UniversityPassageKeyMaxCount>( reg() ).get_value() );

  std::size_t barrels = 0;
  std::size_t key_chests = 0;
  for ( const auto &[interior, type] : m_main_rooms )
  {
    // the admin offices hold the passage keys, the labs the TNT barrels
    const bool admin = type == Cmp::University::LeverPath::Group::ADMIN;
    const int wanted = admin ? key_chest_max : barrel_max;
    if ( wanted == 0 ) continue;
    const auto &room = reg().get<Cmp::University::Room>( m_room_entts.at( m_room_ids.at( cell_index( interior.position ) ) ) );
    if ( room.doorways.empty() ) continue;
    // the connectivity check floods from just inside a doorway, which storage never takes
    const sf::Vector2i seed = room.doorways.front().cells.position - room.doorways.front().outward;

    std::vector<sf::Vector2i> edge = edge_cells( interior );
    std::ranges::shuffle( edge, m_rng );
    int placed = 0;
    for ( const sf::Vector2i cell : edge )
    {
      if ( placed >= wanted ) break;
      if ( not can_place_storage( cell, interior, seed ) ) continue;
      const entt::entity tile = world_tile_at( cell );
      if ( admin ) { Factory::University::create_passage_key_chest( reg(), tile, m_reserved_sm.lock() ); }
      else { Factory::University::create_tnt_barrel( reg(), tile, m_reserved_sm.lock() ); }
      add_to_building_grid( tile, cell );
      ++placed;
    }
    ( admin ? key_chests : barrels ) += static_cast<std::size_t>( placed );
    if ( placed < wanted )
    {
      SPDLOG_DEBUG(
          "University main room at ({}, {}) has room for {} of {} {}",
          interior.position.x,
          interior.position.y,
          placed,
          wanted,
          admin ? "passage key chests" : "TNT barrels"
      );
    }
  }
  return { barrels, key_chests };
}

std::size_t UniversityBuildingGenerator::place_room_decorations()
{
  const int desk_chance = Sys::PersistSystem::get<Cmp::Persist::UniversityDeskChance>( reg() ).get_value();
  const int decoration_chance = Sys::PersistSystem::get<Cmp::Persist::UniversityDeskDecorationChance>( reg() ).get_value();
  if ( desk_chance <= 0 ) return 0;

  const Sprites::SpriteSheet &ss_desk = Sys::SpriteStore::instance().get( Sys::SpriteKey( Factory::University::kDeskSprite ) );
  constexpr std::array<std::string_view, 2> kDecorations{ "sprite.university.decoration.books", "sprite.university.decoration.glassware" };
  auto random_index = [&]( const Sprites::SpriteSheet &ss ) { return static_cast<std::size_t>( roll( 0, static_cast<int>( ss.sheet_size() ) - 1 ) ); };

  std::size_t placed = 0;
  for ( const auto &[interior, type] : m_main_rooms )
  {
    const auto &room = reg().get<Cmp::University::Room>( m_room_entts.at( m_room_ids.at( cell_index( interior.position ) ) ) );
    if ( room.doorways.empty() ) continue;
    // the connectivity check floods from just inside a doorway, which a desk never takes
    const sf::Vector2i seed = room.doorways.front().cells.position - room.doorways.front().outward;

    std::vector<sf::Vector2i> edge = edge_cells( interior );
    std::ranges::shuffle( edge, m_rng );
    for ( const sf::Vector2i cell : edge )
    {
      if ( roll( 1, 100 ) > desk_chance ) continue;
      if ( m_keep_clear.at( cell_index( cell ) ) or is_capped( cell ) or is_area_blocked( sf::IntRect{ cell, { 1, 1 } } ) ) continue;
      bool by_door = false;
      for ( const Utils::Cardinal dir : Utils::Cardinal() )
      {
        const sf::Vector2i next = cell + dir.step();
        by_door = by_door or ( in_bounds( next ) and get_cell( next ) == CellKind::DOOR );
      }
      // the desk sprite stands taller than its cell, so desks stacked up the east and west walls would overlap: keep a
      // gap between them (the north row is unaffected, nothing above it holds a desk)
      const bool desk_above_or_below = has_desk( cell + sf::Vector2i{ 0, -1 } ) or has_desk( cell + sf::Vector2i{ 0, 1 } );
      if ( by_door or desk_above_or_below or not is_interior_connected( interior, seed, cell ) ) continue;

      const entt::entity tile = world_tile_at( cell );
      std::optional<Factory::University::DeskDecoration> decoration;
      if ( roll( 1, 100 ) <= decoration_chance )
      {
        const Sys::SpriteKey key( kDecorations.at( static_cast<std::size_t>( roll( 0, 1 ) ) ) );
        decoration = Factory::University::DeskDecoration{
            .sprite_key = key,
            .sprite_idx = random_index( Sys::SpriteStore::instance().get( key ) ),
        };
      }
      Factory::University::create_desk( reg(), tile, random_index( ss_desk ), decoration, m_reserved_sm.lock() );
      add_to_building_grid( tile, cell );
      ++placed;
    }
  }
  return placed;
}

bool UniversityBuildingGenerator::is_obstructed( sf::Vector2i cell ) const
{
  const auto reserved_sm = m_reserved_sm.lock();
  if ( not reserved_sm ) return false;
  const Cmp::Position pos( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF );
  return std::ranges::any_of(
      reserved_sm->at( pos ),
      [&]( entt::entity e ) { return reg().valid( e ) and reg().any_of<Cmp::Obstacle, Cmp::University::ApparatusSegment>( e ); }
  );
}

bool UniversityBuildingGenerator::has_desk( sf::Vector2i cell ) const
{
  const auto reserved_sm = m_reserved_sm.lock();
  if ( not reserved_sm or not in_bounds( cell ) ) return false;
  const Cmp::Position pos( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF );
  return std::ranges::any_of( reserved_sm->at( pos ), [&]( entt::entity e ) { return reg().valid( e ) and reg().all_of<Cmp::University::Desk>( e ); } );
}

bool UniversityBuildingGenerator::is_interior_connected( const sf::IntRect &interior, sf::Vector2i seed, sf::Vector2i blocked ) const
{
  auto open = [&]( sf::Vector2i c ) { return interior.contains( c ) and c != blocked and not is_obstructed( c ); };
  if ( not open( seed ) ) return false;
  std::vector<bool> visited( m_mask.size(), false );
  Utils::Grid::flood_fill( seed, m_map_size, visited, open );
  return std::ranges::all_of(
      Utils::Grid::cells( interior ), [&]( sf::Vector2i c ) { return visited.at( cell_index( c ) ) or not open( c ); }
  );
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
    SPDLOG_WARN( "University authored room doorway at ({}, {}) can't be reached from the spawn area", door.cells.position.x, door.cells.position.y );
    ++unreached;
  }
  SPDLOG_DEBUG( "University authored rooms: {}/{} doorways reachable from the spawn area", doorways.size() - unreached, doorways.size() );
}

std::vector<Cmp::University::StructureBase::Doorway> UniversityBuildingGenerator::objective_doorways() const
{
  std::vector<Cmp::University::StructureBase::Doorway> doorways;
  for ( const auto *room : in_creation_order<Cmp::University::ObjectiveRoom>() )
  {
    doorways.insert( doorways.end(), room->doorways.begin(), room->doorways.end() );
  }
  return doorways;
}

bool UniversityBuildingGenerator::is_allowed_interior( sf::Vector2i interior, int min_area )
{
  return interior.x >= kMinInteriorSide and interior.y >= kMinInteriorSide and interior.x * interior.y >= min_area and
         std::max( interior.x, interior.y ) <= kMaxInteriorSideRatio * std::min( interior.x, interior.y );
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
    // a wall cap drawn over the cell counts too: it would hide anything placed there
    return ( reserved_sm and ( not reserved_sm->at( pos ).empty() or Utils::Obstacle::is_under_cap( reg(), *reserved_sm, pos ) ) ) or
           ( item_sm and not item_sm->at( pos ).empty() );
  }
  );
}

bool UniversityBuildingGenerator::is_capped( sf::Vector2i cell ) const
{
  const sf::Vector2i below = cell + sf::Vector2i{ 0, 1 };
  return in_bounds( below ) and is_wall( get_cell( below ) ) and get_cell( cell ) != CellKind::DOOR;
}

bool UniversityBuildingGenerator::is_protected( CellKind kind )
{
  return kind == CellKind::OBJECTIVE or kind == CellKind::BOUNDARY;
}

bool UniversityBuildingGenerator::is_wall( CellKind kind )
{
  return kind == CellKind::WALL or kind == CellKind::FILL or kind == CellKind::SECRET;
}

bool UniversityBuildingGenerator::is_floor( CellKind kind )
{
  return kind == CellKind::ROOM or kind == CellKind::CORRIDOR or kind == CellKind::DOOR or kind == CellKind::PASSAGE;
}

bool UniversityBuildingGenerator::is_carvable( sf::Vector2i cell ) const
{
  return cell.x >= 2 and cell.y >= 3 and cell.x <= m_map_size.x - 3 and cell.y <= m_map_size.y - 3;
}

bool UniversityBuildingGenerator::in_bounds( sf::Vector2i cell ) const
{
  return Utils::Grid::in_bounds( cell, m_map_size );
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
