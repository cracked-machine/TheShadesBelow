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
#include <string_view>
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

/* static */ std::string_view UniversityLeverRouter::describe( FailReason reason )
{
  switch ( reason )
  {
    case FailReason::NO_MAIN_PATH:
      return "its group has no main path";
    case FailReason::LINE_OVER_TARGET:
      return "a line already runs over its cell";
    case FailReason::NO_FREE_JOIN_LANE:
      return "the only lanes of its group's tree in reach are kept free of branches (near the door or beside a junction)";
    case FailReason::CROSSED_LANES:
      return "the other groups' lanes in the way are already crossed by another branch";
    case FailReason::ENDS_OR_JUNCTIONS:
      return "other groups' lines are in the way at their ends or junctions";
    case FailReason::CROSSED_ENDS_OR_JUNCTIONS:
      return "other groups' lines are in the way at their ends, junctions and already crossed lanes";
    case FailReason::ALONG_OTHER_LINES:
      return "it would have to run along another group's line";
    case FailReason::OWN_GROUP_IN_WAY:
      return "its own group's lines cut it off";
    case FailReason::BOTH_IN_WAY:
      return "both its own and other groups' lines are in the way";
    case FailReason::NO_JOINABLE_LANE:
      return "no free lane of its group's tree can be reached over the floor";
  }
  return "unknown";
}

/* static */ UniversityLeverRouter::Axis UniversityLeverRouter::axis_through( sf::Vector2i before, sf::Vector2i lane, sf::Vector2i after )
{
  if ( lane - before != after - lane ) return Axis::CORNER;
  return before.y == lane.y ? Axis::HORIZONTAL : Axis::VERTICAL;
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

std::vector<UniversityLeverRouter::Group> UniversityLeverRouter::route( const Candidates &candidates )
{
  m_cell_group.assign( m_map.floor.size(), kNone );
  for ( std::size_t group = 0; group < candidates.size(); ++group )
  {
    for ( const auto &cell : candidates.at( group ) )
    {
      m_cell_group.at( cell_index( cell ) ) = static_cast<int>( group );
    }
  }

  m_failures.clear();
  m_stats = Stats{};
  m_routes.clear();
  add_main_paths( candidates );
  if ( m_routes.empty() )
  {
    for ( std::size_t group = 0; group < candidates.size(); ++group )
    {
      for ( const sf::Vector2i cell : candidates.at( group ) )
      {
        m_failures.push_back( Failure{ .group = group, .target = cell, .reason = FailReason::NO_MAIN_PATH, } );
      }
    }
    return {};
  }

  // from here on the main paths stay where they are
  m_group.assign( m_used.size(), kNone );
  m_joinable.assign( m_used.size(), false );
  for ( auto &targets : m_targets )
  {
    targets.clear();
  }
  for ( const auto &route : m_routes )
  {
    const int group = group_of( route.target );
    for ( std::size_t i = 0; i < route.lanes.size(); ++i )
    {
      const auto idx = static_cast<std::size_t>( node_at( route.lanes.at( i ) ) );
      m_group.at( idx ) = group;
      m_joinable.at( idx ) = i >= kLeadLanes and cell_of( route.lanes.at( i ) ) != route.target;
    }
    m_targets.at( static_cast<std::size_t>( group ) ).push_back( route.target );
  }
  add_branches( candidates );

  std::vector<Group> groups;
  for ( std::size_t index = 0; index < m_targets.size(); ++index )
  {
    if ( m_targets.at( index ).empty() ) continue;
    Group group = split( m_targets.at( index ), static_cast<int>( index ) );
    group.index = index;
    groups.push_back( std::move( group ) );
  }
  return groups;
}

void UniversityLeverRouter::add_main_paths( const Candidates &candidates )
{
  // the groups that get a main path: every non-empty one, as many as the door has starts for
  std::vector<std::size_t> groups;
  for ( std::size_t group = 0; group < candidates.size(); ++group )
  {
    if ( not candidates.at( group ).empty() ) groups.push_back( group );
  }
  if ( groups.size() > m_starts.size() ) groups.resize( m_starts.size() );
  const std::size_t count = groups.size();
  if ( count == 0 ) return;

  // score every set of centres, one per group, by its smallest gap: between two of them, or between one and the door.
  // The door matters less
  struct Centres
  {
    float gap;
    std::vector<sf::Vector2i> cells;
  };
  auto door_gap = [&]( sf::Vector2i cell ) { return kDoorGapWeight * distance( cell, m_map.door.position ); };
  std::vector<Centres> sets;
  auto add_sets = [&]( auto &self, const Centres &chosen ) -> void
  {
    if ( chosen.cells.size() == count )
    {
      sets.push_back( chosen );
      return;
    }
    for ( const auto &cell : candidates.at( groups.at( chosen.cells.size() ) ) )
    {
      Centres next = chosen;
      next.gap = std::min( next.gap, door_gap( cell ) );
      for ( const auto &other : chosen.cells )
      {
        next.gap = std::min( next.gap, distance( cell, other ) );
      }
      next.cells.push_back( cell );
      self( self, next );
    }
  };
  add_sets( add_sets, Centres{ .gap = std::numeric_limits<float>::max(), .cells = {} } );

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

  // none fits: add centres one by one instead, each the furthest from those so far that does fit, from a group without one
  if ( best.size() < count )
  {
    m_routes.clear();
    sync_links();
    std::vector<sf::Vector2i> remaining;
    for ( const std::size_t group : groups )
    {
      remaining.insert( remaining.end(), candidates.at( group ).begin(), candidates.at( group ).end() );
    }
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
      if ( add_line( cell ) )
      {
        // the group has its centre
        const int group = group_of( cell );
        std::erase_if( remaining, [&]( sf::Vector2i other ) { return group_of( other ) == group; } );
      }
      else { remaining.erase( furthest ); }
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

void UniversityLeverRouter::add_branches( const Candidates &candidates )
{
  // per group, its own targets still to try, by distance from its centre. Lines only ever get more in the way, so a
  // target a group can't reach once needn't be tried again
  std::array<std::deque<sf::Vector2i>, kMaxGroups> queues;
  for ( std::size_t group = 0; group < m_targets.size(); ++group )
  {
    if ( m_targets.at( group ).empty() )
    {
      for ( const sf::Vector2i cell : candidates.at( group ) )
      {
        m_failures.push_back( Failure{ .group = group, .target = cell, .reason = FailReason::NO_MAIN_PATH, } );
      }
      continue;
    }
    const sf::Vector2i centre = m_targets.at( group ).front();
    std::vector<sf::Vector2i> cells = candidates.at( group );
    std::ranges::stable_sort( cells, {}, [&]( sf::Vector2i cell ) { return distance( cell, centre ); } );
    queues.at( group ).assign( cells.begin(), cells.end() );
  }

  // the groups take turns, until none can reach another target
  std::vector<std::pair<std::size_t, sf::Vector2i>> unreached;
  bool any_added = true;
  while ( any_added )
  {
    any_added = false;
    for ( std::size_t group = 0; group < queues.size(); ++group )
    {
      auto &queue = queues.at( group );
      bool added = false;
      while ( not added and not queue.empty() )
      {
        const sf::Vector2i cell = queue.front();
        queue.pop_front();
        if ( m_is_target.at( cell_index( cell ) ) ) continue;
        added = add_branch( cell, static_cast<int>( group ), Relax{} );
        if ( not added ) unreached.emplace_back( group, cell );
      }
      any_added = any_added or added;
    }
  }

  // last resort: those left, also crossing other groups' lines at their corners, until none more fit
  const Relax corners{ .corners = true, };
  bool rescued_any = true;
  while ( rescued_any )
  {
    rescued_any = false;
    for ( auto it = unreached.begin(); it != unreached.end(); )
    {
      const auto [group, cell] = *it;
      if ( add_branch( cell, static_cast<int>( group ), corners ) )
      {
        ++m_stats.rescued.at( group );
        it = unreached.erase( it );
        rescued_any = true;
      }
      else { ++it; }
    }
  }
  // the lines only get more in the way, so this is why the rest were never reached
  for ( const auto &[group, cell] : unreached )
  {
    m_failures.push_back( Failure{ .group = group, .target = cell, .reason = why_unreachable( cell, static_cast<int>( group ) ), } );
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

std::vector<int> UniversityLeverRouter::find_branch( sf::Vector2i target, int group, const Relax &relax ) const
{
  // Dijkstra over (lane, heading) states, from the target's lanes to the nearest lane of its group's tree it may join
  constexpr int kHeadings = static_cast<int>( kSteps.size() );
  std::vector<int> dist( m_used.size() * kSteps.size(), std::numeric_limits<int>::max() );
  std::vector<int> parent( dist.size(), kNone );
  using Entry = std::pair<int, int>;
  std::priority_queue<Entry, std::vector<Entry>, std::greater<>> open;
  for ( const auto &offset : { sf::Vector2i{ 0, 0 }, sf::Vector2i{ 1, 0 }, sf::Vector2i{ 0, 1 }, sf::Vector2i{ 1, 1 } } )
  {
    const int node = node_at( ( target * 2 ) + offset );
    // a line already runs under it
    if ( m_used.at( static_cast<std::size_t>( node ) ) ) return {};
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
    return m_used.at( idx ) and m_group.at( idx ) == group and ( m_joinable.at( idx ) or relax.join_any );
  };
  // another group's line, where it runs straight across the way the branch is heading (or turns, in the last-resort pass)
  // and no other branch crosses it yet
  auto can_cross = [&]( int node, int heading )
  {
    const auto idx = static_cast<std::size_t>( node );
    if ( m_group.at( idx ) == group or ( m_crossed.at( idx ) and not relax.recross ) ) return false;
    const Axis across = kSteps.at( static_cast<std::size_t>( heading ) ).x != 0 ? Axis::VERTICAL : Axis::HORIZONTAL;
    const Axis axis = m_axis.at( idx );
    return axis == across or ( relax.corners and axis == Axis::CORNER ) or ( relax.ends and axis == Axis::NONE );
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
    const auto idx = static_cast<std::size_t>( node );
    if ( can_join( node ) )
    {
      goal = state;
      break;
    }
    // on another group's line: straight on across it, unless relaxed
    const bool crossing = m_used.at( idx ) and m_group.at( idx ) != group and not relax.along;
    for ( int next_heading = 0; next_heading < kHeadings; ++next_heading )
    {
      if ( crossing and next_heading != heading ) continue;
      const int next = neighbour( node, static_cast<std::size_t>( next_heading ) );
      if ( next == kNone or not is_open( next ) ) continue;
      // the group's own lines can be joined but not crossed; another group's can be crossed, straight across
      bool crosses = false;
      if ( const auto next_idx = static_cast<std::size_t>( next ); m_used.at( next_idx ) )
      {
        if ( m_group.at( next_idx ) == group )
        {
          if ( not can_join( next ) and not relax.own ) continue;
        }
        else if ( not relax.along )
        {
          if ( ( next_heading != heading and not relax.corners ) or not can_cross( next, next_heading ) ) continue;
          crosses = true;
        }
      }
      const int next_cost = cost + 1 + ( next_heading == heading ? 0 : kTurnCost ) + ( is_hidden( next ) ? kHiddenCost : 0 ) +
                            ( is_beside_line( next ) ? kBesideCost : 0 ) + ( crosses ? kCrossCost : 0 );
      const auto next_state = ( next * kHeadings ) + next_heading;
      if ( next_cost >= dist.at( static_cast<std::size_t>( next_state ) ) ) continue;
      dist.at( static_cast<std::size_t>( next_state ) ) = next_cost;
      parent.at( static_cast<std::size_t>( next_state ) ) = state;
      open.emplace( next_cost, next_state );
    }
  }
  if ( goal == kNone ) return {};

  // the search ran from the target, so its parents lead there from the group's tree
  std::vector<int> chain{ goal / kHeadings };
  for ( int state = parent.at( static_cast<std::size_t>( goal ) ); state != kNone; state = parent.at( static_cast<std::size_t>( state ) ) )
  {
    chain.push_back( state / kHeadings );
  }
  return chain;
}

UniversityLeverRouter::FailReason UniversityLeverRouter::why_unreachable( sf::Vector2i target, int group ) const
{
  for ( const auto &offset : { sf::Vector2i{ 0, 0 }, sf::Vector2i{ 1, 0 }, sf::Vector2i{ 0, 1 }, sf::Vector2i{ 1, 1 } } )
  {
    if ( m_used.at( static_cast<std::size_t>( node_at( ( target * 2 ) + offset ) ) ) ) return FailReason::LINE_OVER_TARGET;
  }
  // from the last-resort pass's rules, leaving out one more at a time
  auto reaches = [&]( const Relax &relax ) { return not find_branch( target, group, relax ).empty(); };
  if ( reaches( Relax{ .corners = true, .join_any = true, } ) ) return FailReason::NO_FREE_JOIN_LANE;
  if ( reaches( Relax{ .corners = true, .recross = true, } ) ) return FailReason::CROSSED_LANES;
  if ( reaches( Relax{ .corners = true, .ends = true, } ) ) return FailReason::ENDS_OR_JUNCTIONS;
  if ( reaches( Relax{ .corners = true, .recross = true, .ends = true, } ) ) return FailReason::CROSSED_ENDS_OR_JUNCTIONS;
  if ( reaches( Relax{ .corners = true, .along = true, } ) ) return FailReason::ALONG_OTHER_LINES;
  if ( reaches( Relax{ .corners = true, .own = true, } ) ) return FailReason::OWN_GROUP_IN_WAY;
  if ( reaches( Relax{ .along = true, .join_any = true, .own = true, } ) ) return FailReason::BOTH_IN_WAY;
  return FailReason::NO_JOINABLE_LANE;
}

bool UniversityLeverRouter::add_branch( sf::Vector2i target, int group, const Relax &relax )
{
  const std::vector<int> chain = find_branch( target, group, relax );
  if ( chain.empty() ) return false;

  // one branch per lane, and none can cross a junction
  const auto join = static_cast<std::size_t>( chain.front() );
  m_joinable.at( join ) = false;
  m_axis.at( join ) = Axis::NONE;
  for ( std::size_t i = 1; i < chain.size(); ++i )
  {
    const int node = chain.at( i );
    const auto idx = static_cast<std::size_t>( node );
    const int previous = chain.at( i - 1 );
    // another group's line: it keeps the lane, the branch only crosses it, and no branch of its own may leave there
    if ( m_used.at( idx ) )
    {
      ++m_stats.crossings;
      if ( m_axis.at( idx ) == Axis::CORNER ) ++m_stats.corner_crossings;
      m_crossed.at( idx ) = true;
      m_cross_prev.at( idx ) = previous;
      m_joinable.at( idx ) = false;
      continue;
    }
    m_used.at( idx ) = true;
    m_prev.at( idx ) = previous;
    m_group.at( idx ) = group;
    if ( i + 1 < chain.size() ) m_axis.at( idx ) = axis_through( lane_at( previous ), lane_at( node ), lane_at( chain.at( i + 1 ) ) );
    // later branches may leave this one, but not right beside its own junction or in its target's cell
    m_joinable.at( idx ) = i > 1 and cell_of( lane_at( node ) ) != target;
  }
  m_is_target.at( cell_index( target ) ) = true;
  m_targets.at( static_cast<std::size_t>( group ) ).push_back( target );
  return true;
}

UniversityLeverRouter::Group UniversityLeverRouter::split( const std::vector<sf::Vector2i> &targets, int group_index ) const
{
  // towards the door along the group's own lines: where one crosses another group's line, the lane is that line's
  auto prev_of = [&]( int node )
  {
    const auto idx = static_cast<std::size_t>( node );
    return m_group.at( idx ) == group_index ? m_prev.at( idx ) : m_cross_prev.at( idx );
  };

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
    for ( int node = end; node != kNone; node = prev_of( node ) )
    {
      ++leads_to.at( static_cast<std::size_t>( node ) );
    }
  }

  Group group;
  // per branch: the lane where it leaves the main path, or kNone if it runs all the way to the door
  std::vector<int> junctions;
  for ( std::size_t i = 0; i < ends.size(); ++i )
  {
    Line branch;
    int node = ends.at( i );
    for ( ; node != kNone; node = prev_of( node ) )
    {
      branch.lanes.push_back( lane_at( node ) );
      // include the lane where it leaves the main path
      if ( leads_to.at( static_cast<std::size_t>( node ) ) > 1 ) break;
    }
    junctions.push_back( node );
    std::ranges::reverse( branch.lanes );
    group.branches.push_back( Branch{
        .target = targets.at( i ),
        .line = std::move( branch ),
        .main_path = {},
    } );
  }

  // the main path: every lane from a junction to the door. Per lane, how many main path lanes lead on from it
  std::vector<bool> on_main_path( m_used.size(), false );
  std::vector<int> leads_on( m_used.size(), 0 );
  for ( const int junction : junctions )
  {
    for ( int node = junction; node != kNone; node = prev_of( node ) )
    {
      const auto idx = static_cast<std::size_t>( node );
      if ( on_main_path.at( idx ) ) break;
      on_main_path.at( idx ) = true;
      if ( const int prev = prev_of( node ); prev != kNone ) ++leads_on.at( static_cast<std::size_t>( prev ) );
    }
  }

  // it is cut into pieces at every junction and fork, so a branch's way to the door takes in only the pieces on it
  std::vector<bool> is_cut( m_used.size(), false );
  for ( const int junction : junctions )
  {
    if ( junction != kNone ) is_cut.at( static_cast<std::size_t>( junction ) ) = true;
  }
  for ( std::size_t idx = 0; idx < leads_on.size(); ++idx )
  {
    if ( leads_on.at( idx ) > 1 ) is_cut.at( idx ) = true;
  }

  // per cut: the index of the piece from the cut before it (or the door) to it, or kNone if that is a single lane
  std::vector<int> piece_ending_at( m_used.size(), kNone );
  for ( std::size_t idx = 0; idx < is_cut.size(); ++idx )
  {
    if ( not is_cut.at( idx ) ) continue;
    Line piece;
    for ( int node = static_cast<int>( idx ); node != kNone; node = prev_of( node ) )
    {
      piece.lanes.push_back( lane_at( node ) );
      // include the cut it starts at, so the pieces join up
      if ( node != static_cast<int>( idx ) and is_cut.at( static_cast<std::size_t>( node ) ) ) break;
    }
    if ( piece.lanes.size() < 2 ) continue;
    std::ranges::reverse( piece.lanes );
    piece_ending_at.at( idx ) = static_cast<int>( group.main_path.size() );
    group.main_path.push_back( std::move( piece ) );
  }

  // the pieces each branch's way to the door runs along
  for ( std::size_t i = 0; i < group.branches.size(); ++i )
  {
    auto &route = group.branches.at( i ).main_path;
    for ( int node = junctions.at( i ); node != kNone; node = prev_of( node ) )
    {
      const int piece = piece_ending_at.at( static_cast<std::size_t>( node ) );
      if ( piece != kNone ) route.push_back( static_cast<std::size_t>( piece ) );
    }
    std::ranges::reverse( route );
  }
  return group;
}

void UniversityLeverRouter::sync_links()
{
  const auto lane_count = static_cast<std::size_t>( m_map.size.x ) * static_cast<std::size_t>( m_map.size.y ) * 4;
  m_next.assign( lane_count, kNone );
  m_prev.assign( lane_count, kNone );
  m_used.assign( lane_count, false );
  m_axis.assign( lane_count, Axis::NONE );
  m_crossed.assign( lane_count, false );
  m_cross_prev.assign( lane_count, kNone );
  m_is_target.assign( m_map.floor.size(), false );
  for ( const auto &route : m_routes )
  {
    m_is_target.at( cell_index( route.target ) ) = true;
    int previous = kNone;
    for ( std::size_t i = 0; i < route.lanes.size(); ++i )
    {
      const sf::Vector2i lane = route.lanes.at( i );
      const int node = node_at( lane );
      m_used.at( static_cast<std::size_t>( node ) ) = true;
      m_prev.at( static_cast<std::size_t>( node ) ) = previous;
      if ( previous != kNone ) m_next.at( static_cast<std::size_t>( previous ) ) = node;
      if ( i > 0 and i + 1 < route.lanes.size() )
      {
        m_axis.at( static_cast<std::size_t>( node ) ) = axis_through( route.lanes.at( i - 1 ), lane, route.lanes.at( i + 1 ) );
      }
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
