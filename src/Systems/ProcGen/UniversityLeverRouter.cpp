#include <Systems/ProcGen/UniversityLeverRouter.hpp>
#include <Utils/Constants.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <deque>
#include <functional>
#include <limits>
#include <queue>
#include <ranges>
#include <utility>

namespace Game::Sys::ProcGen
{

namespace
{

//! @brief The four orthogonal steps between lanes.
constexpr std::array<sf::Vector2i, 4> kSteps{ sf::Vector2i{ 0, -1 }, sf::Vector2i{ 1, 0 }, sf::Vector2i{ 0, 1 }, sf::Vector2i{ -1, 0 } };

//! @brief The grid cell a lane is in.
sf::Vector2i cell_of( sf::Vector2i lane ) { return lane / 2; }

//! @brief Straight-line distance between two cells.
float distance( sf::Vector2i a, sf::Vector2i b ) { return sf::Vector2f( a - b ).length(); }

} // namespace

std::vector<sf::Vector2f> UniversityLeverRouter::Line::points() const
{
  const sf::Vector2f lane_px = Constants::kGridSizePxF * 0.5f;
  std::vector<sf::Vector2f> result;
  for ( std::size_t i = 0; i < lanes.size(); ++i )
  {
    const bool is_end = i == 0 or i + 1 == lanes.size();
    if ( not is_end and lanes.at( i ) - lanes.at( i - 1 ) == lanes.at( i + 1 ) - lanes.at( i ) ) continue;
    result.push_back( ( sf::Vector2f( lanes.at( i ) ) + sf::Vector2f{ 0.5f, 0.5f } ).componentWiseMul( lane_px ) );
  }
  return result;
}

UniversityLeverRouter::UniversityLeverRouter( Map map )
    : m_map( std::move( map ) )
{
  const sf::Vector2i lo = m_map.door.position * 2;
  const sf::Vector2i hi = ( m_map.door.position + m_map.door.size ) * 2 - sf::Vector2i{ 1, 1 };
  const sf::Vector2i inward = -m_map.outward;
  for ( int y = lo.y; y <= hi.y; ++y )
  {
    for ( int x = lo.x; x <= hi.x; ++x )
    {
      // the row or column of the door furthest inward
      const bool innermost = inward.x != 0 ? x == ( inward.x > 0 ? hi.x : lo.x ) : y == ( inward.y > 0 ? hi.y : lo.y );
      if ( innermost ) m_starts.push_back( node_at( { x, y } ) );
    }
  }
}

std::vector<UniversityLeverRouter::Group> UniversityLeverRouter::route( const std::vector<sf::Vector2i> &candidates, std::size_t count )
{
  m_routes.clear();
  add_main_paths( candidates, std::min( { count, kMaxGroups, m_starts.size() } ) );
  if ( m_routes.empty() ) return {};

  // from here on the main paths stay where they are
  m_group.assign( m_used.size(), kNone );
  m_joinable.assign( m_used.size(), false );
  m_targets.clear();
  for ( const auto &route : m_routes )
  {
    for ( std::size_t i = 0; i < route.lanes.size(); ++i )
    {
      const auto idx = static_cast<std::size_t>( node_at( route.lanes.at( i ) ) );
      m_group.at( idx ) = static_cast<int>( m_targets.size() );
      m_joinable.at( idx ) = i >= kLeadLanes and cell_of( route.lanes.at( i ) ) != route.target;
    }
    m_targets.push_back( { route.target } );
  }
  add_branches( candidates, count );

  std::vector<Group> groups;
  for ( const auto &targets : m_targets )
  {
    groups.push_back( split( targets ) );
  }
  return groups;
}

void UniversityLeverRouter::add_main_paths( const std::vector<sf::Vector2i> &candidates, std::size_t count )
{
  // score every set of centres by its smallest gap: between two of them, or between one and the door. The door matters less
  struct Centres
  {
    float gap;
    std::vector<sf::Vector2i> cells;
  };
  auto door_gap = [&]( sf::Vector2i cell ) { return kDoorGapWeight * distance( cell, m_map.door.position ); };
  std::vector<Centres> sets;
  auto add_sets = [&]( auto &self, const Centres &chosen, std::size_t first ) -> void
  {
    if ( chosen.cells.size() == count )
    {
      sets.push_back( chosen );
      return;
    }
    for ( std::size_t i = first; i < candidates.size(); ++i )
    {
      Centres next = chosen;
      next.gap = std::min( next.gap, door_gap( candidates.at( i ) ) );
      for ( const auto &cell : chosen.cells )
      {
        next.gap = std::min( next.gap, distance( candidates.at( i ), cell ) );
      }
      next.cells.push_back( candidates.at( i ) );
      self( self, next, i + 1 );
    }
  };
  count = std::min( count, candidates.size() );
  if ( count == 0 ) return;
  add_sets( add_sets, Centres{ .gap = std::numeric_limits<float>::max(), .cells = {} }, 0 );

  // Choose among the well spread sets in the candidates' (random) order, so that not every building gets the most extreme
  // one. Neighbouring sets have centres in common, so step through them
  const float good = kGoodSpread * std::ranges::max_element( sets, {}, &Centres::gap )->gap;
  std::erase_if( sets, [&]( const Centres &set ) { return set.gap < good; } );
  const std::size_t attempts = std::min( kMaxAttempts, sets.size() );
  std::vector<Route> best;
  auto keep_if_better = [&]()
  {
    if ( m_routes.size() > best.size() ) best = m_routes;
  };
  for ( std::size_t attempt = 0; attempt < attempts and best.size() < count; ++attempt )
  {
    m_routes.clear();
    sync_links();
    for ( const auto &cell : sets.at( attempt * sets.size() / attempts ).cells )
    {
      add_line( cell );
    }
    keep_if_better();
  }

  // none fits: add centres one by one instead, each the furthest from those so far that does fit
  if ( best.size() < count )
  {
    m_routes.clear();
    sync_links();
    std::vector<sf::Vector2i> remaining = candidates;
    while ( m_routes.size() < count and not remaining.empty() )
    {
      const auto furthest = std::ranges::max_element( remaining, {}, [&]( sf::Vector2i cell )
      {
        float gap = door_gap( cell );
        for ( const auto &route : m_routes )
        {
          gap = std::min( gap, distance( cell, route.target ) );
        }
        return gap;
      } );
      const sf::Vector2i cell = *furthest;
      remaining.erase( furthest );
      add_line( cell );
    }
    keep_if_better();
  }
  m_routes = std::move( best );
  sync_links();

  for ( int pass = 0; pass < kStraightenPasses; ++pass )
  {
    for ( auto &route : m_routes )
    {
      straighten( route );
    }
  }
}

void UniversityLeverRouter::add_branches( const std::vector<sf::Vector2i> &candidates, std::size_t count )
{
  // per group, the rooms still to try: those on its own side first, then by distance from its centre. Lines only ever get
  // more in the way, so a room a group can't reach once needn't be tried again
  std::vector<std::deque<sf::Vector2i>> queues;
  for ( const auto &targets : m_targets )
  {
    const sf::Vector2i centre = targets.front();
    auto order = [&]( sf::Vector2i cell )
    {
      const float own = distance( cell, centre );
      const bool other_side = std::ranges::any_of( m_targets, [&]( const auto &other ) { return distance( cell, other.front() ) < own; } );
      return std::pair{ other_side, own };
    };
    std::vector<sf::Vector2i> cells = candidates;
    std::ranges::stable_sort( cells, {}, order );
    queues.emplace_back( cells.begin(), cells.end() );
  }

  // the groups take turns, until none can reach another room
  std::size_t placed = m_targets.size();
  bool any_added = true;
  while ( any_added )
  {
    any_added = false;
    for ( std::size_t group = 0; group < queues.size(); ++group )
    {
      auto &queue = queues.at( group );
      bool added = false;
      while ( placed < count and not added and not queue.empty() )
      {
        const sf::Vector2i cell = queue.front();
        queue.pop_front();
        added = not m_is_target.at( cell_index( cell ) ) and add_branch( cell, static_cast<int>( group ) );
      }
      if ( not added ) continue;
      ++placed;
      any_added = true;
    }
  }
}

bool UniversityLeverRouter::add_line( sf::Vector2i target )
{
  auto at_target = [&]( int node ) { return cell_of( lane_at( node ) ) == target; };
  for ( const auto &route : m_routes )
  {
    if ( std::ranges::any_of( route.lanes, [&]( sf::Vector2i lane ) { return cell_of( lane ) == target; } ) ) return false;
  }

  // Breadth-first search for an augmenting path. Each lane is split into an "in" and an "out" side, joined by a link that
  // carries at most one line. Following a line's links backwards takes the line off them.
  auto in = []( int node ) { return node * 2; };
  auto out = []( int node ) { return ( node * 2 ) + 1; };
  std::vector<int> parent( m_used.size() * 2, kNone );
  std::deque<int> frontier;
  auto visit = [&]( int state, int from )
  {
    if ( parent.at( static_cast<std::size_t>( state ) ) != kNone ) return;
    parent.at( static_cast<std::size_t>( state ) ) = from;
    frontier.push_back( state );
  };
  for ( const int start : m_starts )
  {
    // a start is its own parent; one already starting a line is taken
    const bool taken = m_used.at( static_cast<std::size_t>( start ) ) and m_prev.at( static_cast<std::size_t>( start ) ) == kNone;
    if ( is_open( start ) and not taken ) visit( in( start ), in( start ) );
  }

  int goal = kNone;
  while ( not frontier.empty() and goal == kNone )
  {
    const int state = frontier.front();
    frontier.pop_front();
    const int node = state / 2;
    const auto idx = static_cast<std::size_t>( node );
    if ( state == in( node ) )
    {
      if ( at_target( node ) )
        goal = state;
      else if ( not m_used.at( idx ) )
        visit( out( node ), state );
      else if ( m_prev.at( idx ) != kNone )
        visit( out( m_prev.at( idx ) ), state );
      continue;
    }
    if ( m_used.at( idx ) ) visit( in( node ), state );
    for ( std::size_t direction = 0; direction < kSteps.size(); ++direction )
    {
      const int next = neighbour( node, direction );
      if ( next == kNone or not is_open( next ) or m_next.at( idx ) == next ) continue;
      visit( in( next ), state );
    }
  }
  if ( goal == kNone ) return false;

  // apply it: first take lines off the links it goes back along, then add the links it goes forward along
  std::vector<std::pair<int, int>> added;
  std::vector<std::pair<int, int>> removed;
  int state = goal;
  while ( parent.at( static_cast<std::size_t>( state ) ) != state )
  {
    const int from = parent.at( static_cast<std::size_t>( state ) );
    const int a = from / 2;
    const int b = state / 2;
    if ( a != b )
    {
      if ( from == out( a ) ) { added.emplace_back( a, b ); }
      else { removed.emplace_back( b, a ); }
    }
    state = from;
  }
  std::vector<int> starts{ state / 2 };
  for ( const auto &route : m_routes )
  {
    starts.push_back( node_at( route.lanes.front() ) );
  }
  for ( const auto &[a, b] : removed )
  {
    m_next.at( static_cast<std::size_t>( a ) ) = kNone;
  }
  for ( const auto &[a, b] : added )
  {
    m_next.at( static_cast<std::size_t>( a ) ) = b;
  }

  // read the lines back: the targets may have swapped starts
  std::vector<Route> routes;
  for ( const int start : starts )
  {
    Route route;
    for ( int node = start; node != kNone; node = m_next.at( static_cast<std::size_t>( node ) ) )
    {
      route.lanes.push_back( lane_at( node ) );
    }
    route.target = cell_of( route.lanes.back() );
    routes.push_back( std::move( route ) );
  }
  m_routes = std::move( routes );
  sync_links();
  return true;
}

void UniversityLeverRouter::straighten( Route &route )
{
  // free this line's own lanes; the others stay taken
  for ( const auto &lane : route.lanes )
  {
    m_used.at( static_cast<std::size_t>( node_at( lane ) ) ) = false;
  }
  auto usable = [&]( int node )
  {
    if ( m_used.at( static_cast<std::size_t>( node ) ) ) return false;
    return is_open( node ) or cell_of( lane_at( node ) ) == route.target;
  };

  // Dijkstra over (lane, heading) states
  constexpr int kHeadings = static_cast<int>( kSteps.size() );
  std::vector<int> dist( m_used.size() * kSteps.size(), std::numeric_limits<int>::max() );
  std::vector<int> parent( dist.size(), kNone );
  using Entry = std::pair<int, int>;
  std::priority_queue<Entry, std::vector<Entry>, std::greater<>> open;
  // straight out of the door
  const auto outward = static_cast<int>( std::ranges::find( kSteps, m_map.outward ) - kSteps.begin() );
  for ( const int start : m_starts )
  {
    if ( not usable( start ) ) continue;
    const int state = ( start * kHeadings ) + outward;
    dist.at( static_cast<std::size_t>( state ) ) = 0;
    open.emplace( 0, state );
  }
  int goal = kNone;
  while ( not open.empty() )
  {
    const auto [cost, state] = open.top();
    open.pop();
    if ( cost > dist.at( static_cast<std::size_t>( state ) ) ) continue;
    const int node = state / kHeadings;
    const int heading = state % kHeadings;
    if ( cell_of( lane_at( node ) ) == route.target )
    {
      goal = state;
      break;
    }
    for ( int next_heading = 0; next_heading < kHeadings; ++next_heading )
    {
      const int next = neighbour( node, static_cast<std::size_t>( next_heading ) );
      if ( next == kNone or not usable( next ) ) continue;
      const int next_cost = cost + 1 + ( next_heading == heading ? 0 : kTurnCost ) + ( is_hidden( next ) ? kHiddenCost : 0 );
      const auto next_state = ( next * kHeadings ) + next_heading;
      if ( next_cost >= dist.at( static_cast<std::size_t>( next_state ) ) ) continue;
      dist.at( static_cast<std::size_t>( next_state ) ) = next_cost;
      parent.at( static_cast<std::size_t>( next_state ) ) = state;
      open.emplace( next_cost, next_state );
    }
  }

  // there is always a route: at worst the one it already had
  if ( goal != kNone )
  {
    route.lanes.clear();
    for ( int state = goal; state != kNone; state = parent.at( static_cast<std::size_t>( state ) ) )
    {
      route.lanes.push_back( lane_at( state / kHeadings ) );
    }
    std::ranges::reverse( route.lanes );
  }
  sync_links();
}

bool UniversityLeverRouter::add_branch( sf::Vector2i target, int group )
{
  // Dijkstra over (lane, heading) states, from the target's lanes to the nearest lane of the main path it may join
  constexpr int kHeadings = static_cast<int>( kSteps.size() );
  std::vector<int> dist( m_used.size() * kSteps.size(), std::numeric_limits<int>::max() );
  std::vector<int> parent( dist.size(), kNone );
  using Entry = std::pair<int, int>;
  std::priority_queue<Entry, std::vector<Entry>, std::greater<>> open;
  for ( const auto &offset : { sf::Vector2i{ 0, 0 }, sf::Vector2i{ 1, 0 }, sf::Vector2i{ 0, 1 }, sf::Vector2i{ 1, 1 } } )
  {
    const int node = node_at( ( target * 2 ) + offset );
    // a line already runs under it
    if ( m_used.at( static_cast<std::size_t>( node ) ) ) return false;
    for ( int heading = 0; heading < kHeadings; ++heading )
    {
      const int state = ( node * kHeadings ) + heading;
      dist.at( static_cast<std::size_t>( state ) ) = 0;
      open.emplace( 0, state );
    }
  }
  auto can_join = [&]( int node )
  {
    const auto idx = static_cast<std::size_t>( node );
    return m_joinable.at( idx ) and m_group.at( idx ) == group;
  };
  auto is_beside_line = [&]( int node )
  {
    for ( std::size_t direction = 0; direction < kSteps.size(); ++direction )
    {
      const int next = neighbour( node, direction );
      if ( next != kNone and m_used.at( static_cast<std::size_t>( next ) ) ) return true;
    }
    return false;
  };

  int goal = kNone;
  while ( not open.empty() )
  {
    const auto [cost, state] = open.top();
    open.pop();
    if ( cost > dist.at( static_cast<std::size_t>( state ) ) ) continue;
    const int node = state / kHeadings;
    const int heading = state % kHeadings;
    if ( m_used.at( static_cast<std::size_t>( node ) ) )
    {
      goal = state;
      break;
    }
    for ( int next_heading = 0; next_heading < kHeadings; ++next_heading )
    {
      const int next = neighbour( node, static_cast<std::size_t>( next_heading ) );
      if ( next == kNone or not is_open( next ) ) continue;
      // the main path can be joined, but no line can be crossed
      if ( m_used.at( static_cast<std::size_t>( next ) ) and not can_join( next ) ) continue;
      const int next_cost = cost + 1 + ( next_heading == heading ? 0 : kTurnCost ) + ( is_hidden( next ) ? kHiddenCost : 0 ) +
                            ( is_beside_line( next ) ? kBesideCost : 0 );
      const auto next_state = ( next * kHeadings ) + next_heading;
      if ( next_cost >= dist.at( static_cast<std::size_t>( next_state ) ) ) continue;
      dist.at( static_cast<std::size_t>( next_state ) ) = next_cost;
      parent.at( static_cast<std::size_t>( next_state ) ) = state;
      open.emplace( next_cost, next_state );
    }
  }
  if ( goal == kNone ) return false;

  // the search ran from the target, so its parents lead there from the main path
  int previous = goal / kHeadings;
  // one branch per lane
  m_joinable.at( static_cast<std::size_t>( previous ) ) = false;
  for ( int state = parent.at( static_cast<std::size_t>( goal ) ); state != kNone; state = parent.at( static_cast<std::size_t>( state ) ) )
  {
    const int node = state / kHeadings;
    const auto idx = static_cast<std::size_t>( node );
    m_used.at( idx ) = true;
    m_prev.at( idx ) = previous;
    m_group.at( idx ) = group;
    previous = node;
  }
  m_is_target.at( cell_index( target ) ) = true;
  m_targets.at( static_cast<std::size_t>( group ) ).push_back( target );
  return true;
}

UniversityLeverRouter::Group UniversityLeverRouter::split( const std::vector<sf::Vector2i> &targets ) const
{
  // each line ends at the first lane it reaches in its target's cell, the only one of that cell in use
  std::vector<int> ends;
  for ( const auto &target : targets )
  {
    for ( const auto &offset : { sf::Vector2i{ 0, 0 }, sf::Vector2i{ 1, 0 }, sf::Vector2i{ 0, 1 }, sf::Vector2i{ 1, 1 } } )
    {
      const int node = node_at( ( target * 2 ) + offset );
      if ( m_used.at( static_cast<std::size_t>( node ) ) ) ends.push_back( node );
    }
  }

  // how many targets each lane leads to
  std::vector<int> leads_to( m_used.size(), 0 );
  for ( const int end : ends )
  {
    for ( int node = end; node != kNone; node = m_prev.at( static_cast<std::size_t>( node ) ) )
    {
      ++leads_to.at( static_cast<std::size_t>( node ) );
    }
  }

  Group group;
  std::vector<bool> in_main_path( m_used.size(), false );
  for ( std::size_t i = 0; i < ends.size(); ++i )
  {
    Line branch;
    int node = ends.at( i );
    for ( ; node != kNone; node = m_prev.at( static_cast<std::size_t>( node ) ) )
    {
      branch.lanes.push_back( lane_at( node ) );
      // include the lane where it leaves the main path
      if ( leads_to.at( static_cast<std::size_t>( node ) ) > 1 ) break;
    }
    // the rest of the way to the door, up to a piece already added
    Line shared;
    for ( ; node != kNone; node = m_prev.at( static_cast<std::size_t>( node ) ) )
    {
      shared.lanes.push_back( lane_at( node ) );
      if ( in_main_path.at( static_cast<std::size_t>( node ) ) ) break;
      in_main_path.at( static_cast<std::size_t>( node ) ) = true;
    }
    std::ranges::reverse( branch.lanes );
    std::ranges::reverse( shared.lanes );
    if ( shared.lanes.size() > 1 ) group.main_path.push_back( std::move( shared ) );
    group.branches.push_back( Branch{ .target = targets.at( i ), .line = std::move( branch ) } );
  }
  return group;
}

void UniversityLeverRouter::sync_links()
{
  const auto lane_count = static_cast<std::size_t>( m_map.size.x ) * static_cast<std::size_t>( m_map.size.y ) * 4;
  m_next.assign( lane_count, kNone );
  m_prev.assign( lane_count, kNone );
  m_used.assign( lane_count, false );
  m_is_target.assign( m_map.floor.size(), false );
  for ( const auto &route : m_routes )
  {
    m_is_target.at( cell_index( route.target ) ) = true;
    int previous = kNone;
    for ( const auto &lane : route.lanes )
    {
      const int node = node_at( lane );
      m_used.at( static_cast<std::size_t>( node ) ) = true;
      m_prev.at( static_cast<std::size_t>( node ) ) = previous;
      if ( previous != kNone ) m_next.at( static_cast<std::size_t>( previous ) ) = node;
      previous = node;
    }
  }
}

bool UniversityLeverRouter::is_open( int node ) const
{
  const std::size_t cell = cell_index( cell_of( lane_at( node ) ) );
  return m_map.floor.at( cell ) and not m_is_target.at( cell );
}

bool UniversityLeverRouter::is_hidden( int node ) const
{
  const sf::Vector2i lane = lane_at( node );
  return lane.y % 2 == 1 and m_map.capped.at( cell_index( cell_of( lane ) ) );
}

int UniversityLeverRouter::neighbour( int node, std::size_t direction ) const
{
  const sf::Vector2i lane = lane_at( node ) + kSteps.at( direction );
  if ( lane.x < 0 or lane.y < 0 or lane.x >= m_map.size.x * 2 or lane.y >= m_map.size.y * 2 ) return kNone;
  return node_at( lane );
}

} // namespace Game::Sys::ProcGen
