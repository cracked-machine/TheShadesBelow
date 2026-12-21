#include <Components/Npc/Drknox.hpp>
#include <Components/Persistent/VillagePathMaxWidth.hpp>
#include <Components/Persistent/VillagePathMinWidth.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/SceneSettings/PlayerStartPosition.hpp>
#include <Components/Village/Building.hpp>
#include <Components/Village/Path.hpp>
#include <Components/Wall.hpp>
#include <Factory/WallFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/ProcGen/VillagePathwayGenerator.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Cardinal.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Utils.hpp>

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <numbers>
#include <queue>
#include <utility>

namespace Game::Sys::ProcGen
{

namespace
{

//! @brief 4-connected neighbour offsets.
constexpr std::array<sf::Vector2i, 4> kNeighbours{ sf::Vector2i{ 1, 0 }, sf::Vector2i{ -1, 0 }, sf::Vector2i{ 0, 1 }, sf::Vector2i{ 0, -1 } };

//! @brief 8-connected neighbour offsets, for the distance field.
constexpr std::array<sf::Vector2i, 8> kNeighbours8{ sf::Vector2i{ 1, 0 }, sf::Vector2i{ -1, 0 }, sf::Vector2i{ 0, 1 },  sf::Vector2i{ 0, -1 },
                                                    sf::Vector2i{ 1, 1 }, sf::Vector2i{ -1, 1 }, sf::Vector2i{ 1, -1 }, sf::Vector2i{ -1, -1 } };

//! @brief Distance-field label of cells nearest the scene's boundary wall.
constexpr int kBoundaryLabel{ -2 };
//! @brief Distance-field label of cells not reached by any source.
constexpr int kNoLabel{ -1 };

//! @brief Min-heap entry: (cost, cell index).
using HeapEntry = std::pair<float, int>;
//! @brief Min-heap of HeapEntry.
using MinHeap = std::priority_queue<HeapEntry, std::vector<HeapEntry>, std::greater<>>;

//! @brief A doorway cell and the free cell just outside it, where its route starts.
struct Doorway
{
  //! @brief The doorway (gap in the wall ring), in grid cells.
  sf::Vector2i door;
  //! @brief The cell one step outward from the doorway, in grid cells.
  sf::Vector2i porch;
};

} // namespace

void VillagePathwayGenerator::init( const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &item_sm )
{
  m_reserved_sm = reserved_sm;
  m_item_sm = item_sm;
}

void VillagePathwayGenerator::generate( sf::Vector2u map_grid_size )
{
  m_map_w = static_cast<int>( map_grid_size.x );
  m_map_h = static_cast<int>( map_grid_size.y );
  const int min_width = Sys::PersistSystem::get<Cmp::Persist::VillagePathMinWidth>( reg() ).get_value();
  // tolerate a min/max pair set the wrong way round in the settings menu
  const int max_width = std::max( min_width, Sys::PersistSystem::get<Cmp::Persist::VillagePathMaxWidth>( reg() ).get_value() );

  const std::vector<bool> blocked = make_blocked_grid();
  const std::vector<float> cost = make_cost_grid();
  const std::vector<int> widths = make_width_grid( min_width, max_width );

  // path centerlines; the brush painted around them gives the visible path
  std::vector<bool> network = make_ridge_grid( blocked );
  std::vector<bool> path_cells( blocked.size(), false );
  // the cell just outside each doorway, always drawn as a center tile
  std::vector<bool> porch_cells( blocked.size(), false );

  // ridges are two cells thick (one each side of the equidistant line), so a brush one narrower gives the set width
  for ( std::size_t idx = 0; idx < network.size(); ++idx )
  {
    if ( not network.at( idx ) ) continue;
    paint_brush( cell_of( static_cast<int>( idx ) ), std::max( 1, widths.at( idx ) - 1 ), blocked, path_cells );
  }

  // join a route onto the network and paint it; `taper` narrows it to one cell at its start (a doorway)
  auto add_route = [&]( const std::vector<sf::Vector2i> &route, bool taper )
  {
    for ( std::size_t i = 0; i < route.size(); ++i )
    {
      const sf::Vector2i cell = route.at( i );
      network.at( index( cell ) ) = true;
      const int width = widths.at( index( cell ) );
      paint_brush( cell, taper ? std::min( width, static_cast<int>( i ) + 1 ) : width, blocked, path_cells );
    }
  };

  // the player start, so the village is reachable from where the player enters
  const sf::Vector2f start_px = Utils::scene_setting<Cmp::SceneSettings::PlayerStartPosition>( reg() ).position;
  const sf::Vector2i start_cell = Utils::Grid::px_to_cell( start_px );
  const bool has_start = in_bounds( start_cell );
  const sf::Vector2i start = has_start ? nearest_free( start_cell, blocked ) : sf::Vector2i{ 0, 0 };
  if ( has_start )
  {
    if ( std::ranges::find( network, true ) == network.end() ) { network.at( index( start ) ) = true; }
    else
    {
      const std::vector<sf::Vector2i> route = route_to( { start }, blocked, cost, network );
      if ( route.empty() ) { SPDLOG_WARN( "Player start ({}, {}) cannot reach the village path network", start.x, start.y ); }
      add_route( route, false );
    }
  }

  // Dr Knox flees along the paths only (see Sys::DrKnoxSystem): join where he stands onto the network
  for ( const auto &[knox_entt, knox_cmp, knox_pos_cmp] : reg().view<Cmp::Npc::Drknox, Cmp::Position>().each() )
  {
    const sf::Vector2i knox_cell = Utils::Grid::px_to_cell( knox_pos_cmp.position );
    if ( not in_bounds( knox_cell ) ) continue;
    const sf::Vector2i knox_start = nearest_free( knox_cell, blocked );
    if ( std::ranges::find( network, true ) == network.end() )
    {
      network.at( index( knox_start ) ) = true;
      continue;
    }
    const std::vector<sf::Vector2i> route = route_to( { knox_start }, blocked, cost, network );
    if ( route.empty() ) { SPDLOG_WARN( "Dr Knox ({}, {}) cannot reach the village path network", knox_start.x, knox_start.y ); }
    add_route( route, false );
  }

  // a spur from every doorway with a free cell outside it to the nearest part of the network
  int doorway_count = 0;
  int connected = 0;
  for ( const auto &[entt, building] : reg().view<Cmp::Village::Building>().each() )
  {
    const sf::IntRect outline = building.exterior_cells();
    const int right = outline.position.x + outline.size.x - 1;
    const int bottom = outline.position.y + outline.size.y - 1;
    for ( const sf::Vector2f &door_px : building.m_doorways )
    {
      ++doorway_count;
      const sf::Vector2i door = Utils::Grid::px_to_cell( door_px );
      sf::Vector2i outward{ 0, 0 };
      if ( door.y == outline.position.y )
        outward = { 0, -1 };
      else if ( door.y == bottom )
        outward = { 0, 1 };
      else if ( door.x == outline.position.x )
        outward = { -1, 0 };
      else if ( door.x == right )
        outward = { 1, 0 };
      const sf::Vector2i porch = door + outward;
      if ( outward == sf::Vector2i{ 0, 0 } or not in_bounds( porch ) or blocked.at( index( porch ) ) )
      {
        SPDLOG_WARN( "Village doorway at ({}, {}) has no free cell outside it, no path for it", door.x, door.y );
        continue;
      }
      porch_cells.at( index( porch ) ) = true;
      if ( std::ranges::find( network, true ) == network.end() ) { network.at( index( porch ) ) = true; }
      std::vector<sf::Vector2i> route = route_to( { porch }, blocked, cost, network );
      if ( route.empty() )
      {
        SPDLOG_WARN( "Village doorway at ({}, {}) cannot reach the path network", door.x, door.y );
        continue;
      }
      route.insert( route.begin(), door );
      add_route( route, true );
      ++connected;
    }
  }

  // join every disconnected part of the network onto the main one (the part holding the player start)
  int component_count = 0;
  const std::vector<int> components = label_components( network, component_count );
  if ( component_count > 1 )
  {
    const int main_id = has_start and components.at( index( start ) ) >= 0 ? components.at( index( start ) ) : 0;
    std::vector<bool> main_network( network.size(), false );
    std::vector<std::vector<sf::Vector2i>> parts( static_cast<std::size_t>( component_count ) );
    for ( std::size_t idx = 0; idx < components.size(); ++idx )
    {
      const int id = components.at( idx );
      if ( id < 0 ) continue;
      if ( id == main_id )
        main_network.at( idx ) = true;
      else
        parts.at( static_cast<std::size_t>( id ) ).push_back( cell_of( static_cast<int>( idx ) ) );
    }
    for ( const auto &part : parts )
    {
      if ( part.empty() ) continue;
      const std::vector<sf::Vector2i> route = route_to( part, blocked, cost, main_network );
      if ( route.empty() )
      {
        SPDLOG_WARN( "A village path section at ({}, {}) cannot reach the rest of the network", part.front().x, part.front().y );
        continue;
      }
      add_route( route, false );
      for ( const sf::Vector2i &cell : route )
        main_network.at( index( cell ) ) = true;
      for ( const sf::Vector2i &cell : part )
        main_network.at( index( cell ) ) = true;
    }
  }

  const int cell_count = create_path_entities( path_cells, porch_cells );
  SPDLOG_INFO( "Generated {} village path cells ({} network sections joined), connecting {}/{} doorways", cell_count, component_count, connected,
               doorway_count );
}

bool VillagePathwayGenerator::in_bounds( sf::Vector2i cell ) const { return cell.x >= 0 and cell.y >= 0 and cell.x < m_map_w and cell.y < m_map_h; }

int VillagePathwayGenerator::index( sf::Vector2i cell ) const { return cell.y * m_map_w + cell.x; }

sf::Vector2i VillagePathwayGenerator::cell_of( int idx ) const { return { idx % m_map_w, idx / m_map_w }; }

std::vector<bool> VillagePathwayGenerator::make_blocked_grid() const
{
  std::vector<bool> blocked( static_cast<std::size_t>( m_map_w * m_map_h ), false );
  const auto reserved_sm = m_reserved_sm.lock();
  const auto item_sm = m_item_sm.lock();
  for ( int cy = 0; cy < m_map_h; ++cy )
  {
    for ( int cx = 0; cx < m_map_w; ++cx )
    {
      const Cmp::Position pos( Utils::Grid::cell_to_px( { cx, cy } ), Constants::kGridSizePxF );
      if ( ( reserved_sm and not reserved_sm->at( pos ).empty() ) or ( item_sm and not item_sm->at( pos ).empty() ) )
      {
        blocked.at( index( { cx, cy } ) ) = true;
      }
    }
  }
  // building walls, caps and interior floors are all reserved. Doorways are always open ground: an east/west doorway
  // holds the cap of the wall cell below it, but the path must still reach the door cell.
  for ( const auto &[entt, building] : reg().view<Cmp::Village::Building>().each() )
  {
    for ( const sf::Vector2f &door_px : building.m_doorways )
    {
      const sf::Vector2i door = Utils::Grid::px_to_cell( door_px );
      if ( in_bounds( door ) ) blocked.at( index( door ) ) = false;
    }
  }
  return blocked;
}

std::vector<float> VillagePathwayGenerator::make_cost_grid() const
{
  const std::size_t cell_count = static_cast<std::size_t>( m_map_w * m_map_h );
  Cmp::RandomInt noise_rng{ 0, kNoiseCost };
  std::vector<float> raw( cell_count );
  for ( float &c : raw )
  {
    c = static_cast<float>( noise_rng.gen() );
  }

  // 3x3 box blur: neighbouring cells get similar costs, so routes curve rather than zig-zag
  std::vector<float> cost( cell_count );
  for ( int cy = 0; cy < m_map_h; ++cy )
  {
    for ( int cx = 0; cx < m_map_w; ++cx )
    {
      float sum = 0.f;
      int n = 0;
      for ( int dy = -1; dy <= 1; ++dy )
      {
        for ( int dx = -1; dx <= 1; ++dx )
        {
          const sf::Vector2i c{ cx + dx, cy + dy };
          if ( not in_bounds( c ) ) continue;
          sum += raw.at( index( c ) );
          ++n;
        }
      }
      cost.at( index( { cx, cy } ) ) = 1.f + sum / static_cast<float>( n );
    }
  }
  return cost;
}

std::vector<int> VillagePathwayGenerator::make_width_grid( int min_width, int max_width ) const
{
  // random widths on a coarse lattice, interpolated in between; [min, max + 1) so max_width is reachable
  const int lattice_w = m_map_w / kWidthNoiseSpacing + 2;
  const int lattice_h = m_map_h / kWidthNoiseSpacing + 2;
  Cmp::RandomFloat width_rng{ static_cast<float>( min_width ), static_cast<float>( max_width + 1 ) };
  std::vector<float> lattice( static_cast<std::size_t>( lattice_w * lattice_h ) );
  for ( float &v : lattice )
  {
    v = width_rng.gen();
  }
  auto at = [&]( int lx, int ly ) { return lattice.at( static_cast<std::size_t>( ly * lattice_w + lx ) ); };

  std::vector<int> widths( static_cast<std::size_t>( m_map_w * m_map_h ) );
  for ( int cy = 0; cy < m_map_h; ++cy )
  {
    for ( int cx = 0; cx < m_map_w; ++cx )
    {
      const float fx = static_cast<float>( cx ) / static_cast<float>( kWidthNoiseSpacing );
      const float fy = static_cast<float>( cy ) / static_cast<float>( kWidthNoiseSpacing );
      const int lx = static_cast<int>( fx );
      const int ly = static_cast<int>( fy );
      const float tx = fx - static_cast<float>( lx );
      const float ty = fy - static_cast<float>( ly );
      const float top = std::lerp( at( lx, ly ), at( lx + 1, ly ), tx );
      const float bottom = std::lerp( at( lx, ly + 1 ), at( lx + 1, ly + 1 ), tx );
      const int width = static_cast<int>( std::lerp( top, bottom, ty ) );
      widths.at( index( { cx, cy } ) ) = std::clamp( width, min_width, max_width );
    }
  }
  return widths;
}

std::vector<bool> VillagePathwayGenerator::make_ridge_grid( const std::vector<bool> &blocked ) const
{
  // distance field from every building footprint and the boundary wall, labelling each cell with its nearest source
  std::vector<float> dist( blocked.size(), std::numeric_limits<float>::max() );
  std::vector<int> label( blocked.size(), kNoLabel );
  MinHeap open;
  auto add_source = [&]( sf::Vector2i cell, int id )
  {
    if ( not in_bounds( cell ) ) return;
    const int idx = index( cell );
    dist.at( idx ) = 0.f;
    label.at( idx ) = id;
    open.emplace( 0.f, idx );
  };

  int building_id = 0;
  for ( const auto &[entt, building] : reg().view<Cmp::Village::Building>().each() )
  {
    const sf::IntRect footprint = building.footprint_cells();
    for ( int cy = footprint.position.y; cy < footprint.position.y + footprint.size.y; ++cy )
    {
      for ( int cx = footprint.position.x; cx < footprint.position.x + footprint.size.x; ++cx )
      {
        add_source( { cx, cy }, building_id );
      }
    }
    ++building_id;
  }
  if ( building_id < 2 ) return std::vector<bool>( blocked.size(), false );

  if ( const auto reserved_sm = m_reserved_sm.lock() )
  {
    for ( int cy = 0; cy < m_map_h; ++cy )
    {
      for ( int cx = 0; cx < m_map_w; ++cx )
      {
        const Cmp::Position pos( Utils::Grid::cell_to_px( { cx, cy } ), Constants::kGridSizePxF );
        const auto entities = reserved_sm->at( pos );
        if ( std::ranges::any_of( entities, [&]( entt::entity e ) { return reg().valid( e ) and reg().all_of<Cmp::Wall>( e ); } ) )
        {
          add_source( { cx, cy }, kBoundaryLabel );
        }
      }
    }
  }

  // 8-connected chamfer distance, so diagonal gaps are measured close to their true length
  while ( not open.empty() )
  {
    const auto [d, current] = open.top();
    open.pop();
    if ( d > dist.at( current ) ) continue;
    for ( const sf::Vector2i &step : kNeighbours8 )
    {
      const sf::Vector2i next_cell = cell_of( current ) + step;
      if ( not in_bounds( next_cell ) ) continue;
      const int next = index( next_cell );
      const float nd = d + ( step.x != 0 and step.y != 0 ? std::numbers::sqrt2_v<float> : 1.f );
      if ( nd >= dist.at( next ) ) continue;
      dist.at( next ) = nd;
      label.at( next ) = label.at( current );
      open.emplace( nd, next );
    }
  }

  // ridge: where one building's region meets another's (both sides of the boundary, centring the path on it)
  std::vector<bool> ridge( blocked.size(), false );
  for ( int idx = 0; idx < static_cast<int>( blocked.size() ); ++idx )
  {
    const int own = label.at( idx );
    if ( own < 0 or blocked.at( idx ) ) continue;
    for ( const sf::Vector2i &step : kNeighbours )
    {
      const sf::Vector2i next_cell = cell_of( idx ) + step;
      if ( not in_bounds( next_cell ) ) continue;
      const int other = label.at( index( next_cell ) );
      if ( other >= 0 and other != own )
      {
        ridge.at( idx ) = true;
        break;
      }
    }
  }
  return ridge;
}

sf::Vector2i VillagePathwayGenerator::nearest_free( sf::Vector2i cell, const std::vector<bool> &blocked ) const
{
  std::vector<bool> seen( blocked.size(), false );
  std::queue<sf::Vector2i> frontier;
  frontier.push( cell );
  seen.at( index( cell ) ) = true;
  while ( not frontier.empty() )
  {
    const sf::Vector2i current = frontier.front();
    frontier.pop();
    if ( not blocked.at( index( current ) ) ) return current;
    for ( const sf::Vector2i &step : kNeighbours )
    {
      const sf::Vector2i next = current + step;
      if ( not in_bounds( next ) or seen.at( index( next ) ) ) continue;
      seen.at( index( next ) ) = true;
      frontier.push( next );
    }
  }
  return cell;
}

std::vector<sf::Vector2i> VillagePathwayGenerator::route_to( const std::vector<sf::Vector2i> &from, const std::vector<bool> &blocked,
                                                             const std::vector<float> &cost, const std::vector<bool> &targets ) const
{
  std::vector<float> dist( blocked.size(), std::numeric_limits<float>::max() );
  std::vector<int> parent( blocked.size(), -1 );
  MinHeap open;
  for ( const sf::Vector2i &cell : from )
  {
    dist.at( index( cell ) ) = 0.f;
    open.emplace( 0.f, index( cell ) );
  }

  int reached = -1;
  while ( not open.empty() )
  {
    const auto [d, current] = open.top();
    open.pop();
    if ( d > dist.at( current ) ) continue;
    if ( targets.at( current ) )
    {
      reached = current;
      break;
    }
    for ( const sf::Vector2i &step : kNeighbours )
    {
      const sf::Vector2i next_cell = cell_of( current ) + step;
      if ( not in_bounds( next_cell ) ) continue;
      const int next = index( next_cell );
      if ( blocked.at( next ) and not targets.at( next ) ) continue;
      const float nd = d + cost.at( next );
      if ( nd >= dist.at( next ) ) continue;
      dist.at( next ) = nd;
      parent.at( next ) = current;
      open.emplace( nd, next );
    }
  }
  if ( reached < 0 ) return {};

  std::vector<sf::Vector2i> route;
  for ( int idx = reached; idx >= 0; idx = parent.at( idx ) )
  {
    route.push_back( cell_of( idx ) );
  }
  std::ranges::reverse( route );
  return route;
}

std::vector<int> VillagePathwayGenerator::label_components( const std::vector<bool> &network, int &component_count ) const
{
  std::vector<int> components( network.size(), -1 );
  component_count = 0;
  for ( int idx = 0; idx < static_cast<int>( network.size() ); ++idx )
  {
    if ( not network.at( idx ) or components.at( idx ) >= 0 ) continue;
    std::queue<int> frontier;
    frontier.push( idx );
    components.at( idx ) = component_count;
    while ( not frontier.empty() )
    {
      const int current = frontier.front();
      frontier.pop();
      for ( const sf::Vector2i &step : kNeighbours )
      {
        const sf::Vector2i next_cell = cell_of( current ) + step;
        if ( not in_bounds( next_cell ) ) continue;
        const int next = index( next_cell );
        if ( not network.at( next ) or components.at( next ) >= 0 ) continue;
        components.at( next ) = component_count;
        frontier.push( next );
      }
    }
    ++component_count;
  }
  return components;
}

void VillagePathwayGenerator::paint_brush( sf::Vector2i cell, int width, const std::vector<bool> &blocked, std::vector<bool> &path_cells ) const
{
  const int lo = -( width - 1 ) / 2;
  const int hi = width / 2;
  for ( int dy = lo; dy <= hi; ++dy )
  {
    for ( int dx = lo; dx <= hi; ++dx )
    {
      // trim the corners of wide brushes for softer edges
      const bool corner = ( dx == lo or dx == hi ) and ( dy == lo or dy == hi );
      if ( width >= 4 and corner ) continue;
      const sf::Vector2i c = cell + sf::Vector2i{ dx, dy };
      if ( not in_bounds( c ) or blocked.at( index( c ) ) ) continue;
      path_cells.at( index( c ) ) = true;
    }
  }
}

int VillagePathwayGenerator::create_path_entities( const std::vector<bool> &path_cells, const std::vector<bool> &center_cells )
{
  // a sprite sheet plus a variant picker sized to it
  struct Tile
  {
    const Sprites::SpriteSheet *sheet;
    Cmp::RandomInt variant_rng;
  };
  auto make_tile = []( const Sys::SpriteKey &name )
  {
    const Sprites::SpriteSheet &sheet = Sys::SpriteStore::instance().get( name );
    return Tile{ &sheet, Cmp::RandomInt{ 0, static_cast<int>( sheet.sheet_size() ) - 1 } };
  };

  Tile center_tile = make_tile( "sprite.village.path.center" );
  // indexed by Utils::Cardinal::Value: East, South, West, North
  std::array<Tile, Utils::Cardinal::Count> edge_tiles{ make_tile( "sprite.village.path.east" ), make_tile( "sprite.village.path.south" ),
                                                       make_tile( "sprite.village.path.west" ), make_tile( "sprite.village.path.north" ) };
  const auto reserved_sm = m_reserved_sm.lock();

  int count = 0;
  for ( std::size_t idx = 0; idx < path_cells.size(); ++idx )
  {
    if ( not path_cells.at( idx ) ) continue;
    const sf::Vector2i cell = cell_of( static_cast<int>( idx ) );

    auto is_path = [&]( sf::Vector2i c ) { return in_bounds( c ) and path_cells.at( index( c ) ); };

    // an edge tile only where exactly one side borders non-path; corners, tapers and dead ends stay center tiles
    int exposed_count = 0;
    Utils::Cardinal exposed_side;
    for ( auto c : Utils::Cardinal() )
    {
      if ( is_path( cell + sf::Vector2i( c.vector() ) ) ) continue;
      ++exposed_count;
      exposed_side = c;
    }

    // ...and only where the path is at least two cells wide: both diagonals behind the open side must be path too.
    // Otherwise the cell is on a one-wide path where a branch joins it (e.g. a T-junction), so it stays a center tile.
    bool wide = false;
    if ( exposed_count == 1 )
    {
      const sf::Vector2i out( exposed_side.vector() );
      const sf::Vector2i across{ out.y, out.x };
      wide = is_path( cell - out + across ) and is_path( cell - out - across );
    }
    Tile &tile = wide and not center_cells.at( idx ) ? edge_tiles.at( static_cast<std::size_t>( exposed_side.value() ) ) : center_tile;

    const sf::Vector2f pos_px = Utils::Grid::cell_to_px( cell );
    const int sprite_index = tile.variant_rng.gen();
    const auto entt = Factory::Wall::add_path_entity( reg(), pos_px, *tile.sheet, static_cast<std::size_t>( sprite_index ) );
    reg().emplace<Cmp::Village::Path>( entt );
    if ( reserved_sm ) reserved_sm->insert( entt, Cmp::Position( pos_px, Constants::kGridSizePxF ) );
    ++count;
  }
  return count;
}

} // namespace Game::Sys::ProcGen
