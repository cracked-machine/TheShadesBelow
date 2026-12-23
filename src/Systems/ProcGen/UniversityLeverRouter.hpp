#ifndef SRC_SYSTEMS_PROCGEN_UNIVERSITYLEVERROUTER_HPP__
#define SRC_SYSTEMS_PROCGEN_UNIVERSITYLEVERROUTER_HPP__

#include <Utils/Grid.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <array>
#include <cstddef>
#include <vector>

namespace Game::Sys::ProcGen
{

//! @brief Routes lines on the floor from the central door to the university rooms' levers and chests ("targets"). The
//!        targets come in up to kMaxGroups groups, given by the caller (one per main room type), each with a main path
//!        that its targets branch off.
//! @details Works on a grid of half cells ("lanes"), so lines can run side by side along a corridor. Lines of different
//!          groups never overlap or cross; those of one group form a tree, starting at the door.
//!          1. Each group gets one of its targets as its centre, chosen as a set to be far from each other and from the door, and a main
//!             path to it. The main paths are added one by one with an augmenting path search (max flow with one line per
//!             lane), which may re-route those already placed to make space but never drops one. Each is then re-routed
//!             with the others fixed, to straighten it and keep it out from under wall caps.
//!          2. The groups take turns to add their own target nearest their centre, so they grow outwards and stay even.
//!             Each target gets a branch of its own straight off its group's main path: branches never share a lane or
//!             lead off each other.
class UniversityLeverRouter
{
public:
  //! @brief The building to route through. Masks are row-major, map_size.x * map_size.y cells.
  struct Map
  {
    //! @brief Map size in grid cells.
    sf::Vector2i size;
    //! @brief Per cell: whether it is floor. Includes the central door's own cells.
    std::vector<bool> floor;
    //! @brief Per cell: whether a wall cap covers its lower half.
    std::vector<bool> capped;
    //! @brief The central door, in grid cells.
    sf::IntRect door;
    //! @brief Unit step out of the central door, away from the room it closes.
    sf::Vector2i outward;
  };

  //! @brief How many groups of targets there can be.
  static constexpr std::size_t kMaxGroups{ 3 };

  //! @brief Possible target cells per group, in order of preference, at most one per room.
  using Candidates = std::array<std::vector<sf::Vector2i>, kMaxGroups>;

  //! @brief An unbroken stretch of line.
  struct Line
  {
    //! @brief The lanes the line runs through, from the door's end, in half cells.
    std::vector<sf::Vector2i> lanes;

    //! @brief The line's ends and corners, in world pixels.
    [[nodiscard]] std::vector<sf::Vector2f> points() const;
  };

  //! @brief A chosen target and the line that leads to it alone.
  struct Branch
  {
    //! @brief The target's grid cell: one of the candidates.
    sf::Vector2i target;
    //! @brief From the main path to the target. From the door if the group has no main path.
    Line line;
  };

  //! @brief Targets that share a main path.
  struct Group
  {
    //! @brief The group's index in the Candidates given to route().
    std::size_t index{ 0 };
    //! @brief The line that leads to more than one of the group's targets, starting at the door. Every branch starts on
    //!        it, each at a different lane. Empty if the group has one target.
    std::vector<Line> main_path;
    //! @brief One per target.
    std::vector<Branch> branches;
  };

  //! @brief Construct a new UniversityLeverRouter object
  explicit UniversityLeverRouter( Map map );

  //! @brief Route a line to every candidate that fits.
  //! @param candidates The possible target cells of each group.
  //! @return The groups with at least one target, in index order; a group whose main path doesn't fit is left out, and
  //!         a candidate no line reaches has no branch.
  [[nodiscard]] std::vector<Group> route( const Candidates &candidates );

private:
  //! @brief A line from the door to a group's centre: its first target.
  struct Route
  {
    //! @brief The target's grid cell.
    sf::Vector2i target;
    //! @brief From the door to the target, in half cells.
    std::vector<sf::Vector2i> lanes;
  };

  //! @brief Node index meaning "none".
  static constexpr int kNone{ -1 };
  //! @brief Extra cost of a turn when straightening a line.
  static constexpr int kTurnCost{ 12 };
  //! @brief Extra cost of a lane hidden by a wall cap when straightening a line.
  static constexpr int kHiddenCost{ 6 };
  //! @brief Extra cost of a branch lane next to another line, so branches don't hug other lines needlessly.
  static constexpr int kBesideCost{ 2 };
  //! @brief Length in lanes of the start of each main path that no room may join, so the groups can be told apart at the door.
  static constexpr std::size_t kLeadLanes{ 8 };
  //! @brief How well spread a set of centres must be to be chosen at random, relative to the best set.
  static constexpr float kGoodSpread{ 0.95f };
  //! @brief How much a centre's distance from the door counts, relative to its distance from the other centres.
  static constexpr float kDoorGapWeight{ 2.f };
  //! @brief How many of those sets to try if their main paths don't all fit.
  static constexpr std::size_t kMaxAttempts{ 8 };
  //! @brief How many times every line is straightened, as moving one can free up space for another.
  static constexpr int kStraightenPasses{ 3 };

  //! @brief Start the groups: choose a centre for each non-empty group (as many as the door has room for) and route lines
  //!        that don't overlap to them.
  void add_main_paths( const Candidates &candidates );

  //! @brief Grow the groups outwards from their centres to all their candidates, or as many as fit.
  void add_branches( const Candidates &candidates );

  //! @brief The group whose candidate is at `cell`, or kNone.
  [[nodiscard]] int group_of( sf::Vector2i cell ) const { return m_cell_group.at( cell_index( cell ) ); }

  //! @brief Add a line from the door to `target`, re-routing the others as needed.
  //! @return false if it doesn't fit; the lines are then unchanged.
  bool add_line( sf::Vector2i target );

  //! @brief Join `target` to the nearest free lane of a group's main path.
  //! @return false if there is no way to one.
  bool add_branch( sf::Vector2i target, int group );

  //! @brief Split a group's tree of lines into its main path and branches.
  [[nodiscard]] Group split( const std::vector<sf::Vector2i> &targets ) const;

  //! @brief Re-route one line with the others fixed.
  void straighten( Route &route );

  //! @brief Rebuild m_next, m_prev, m_used and m_is_target from m_routes.
  void sync_links();

  //! @brief Whether a lane is on the floor and not under a chosen target.
  [[nodiscard]] bool is_open( int node ) const;

  //! @brief Whether a wall cap covers a lane.
  [[nodiscard]] bool is_hidden( int node ) const;

  //! @brief The index of a cell in the masks.
  [[nodiscard]] std::size_t cell_index( sf::Vector2i cell ) const { return Utils::Grid::cell_index( cell, m_map.size.x ); }

  //! @brief The lane next to `node` in one of the four directions, or kNone outside the map.
  [[nodiscard]] int neighbour( int node, std::size_t direction ) const;

  //! @brief The lane index of a half cell.
  [[nodiscard]] int node_at( sf::Vector2i lane ) const { return ( lane.y * m_map.size.x * 2 ) + lane.x; }

  //! @brief The half cell of a lane index.
  [[nodiscard]] sf::Vector2i lane_at( int node ) const { return { node % ( m_map.size.x * 2 ), node / ( m_map.size.x * 2 ) }; }

  //! @brief The building.
  Map m_map;
  //! @brief The lanes a line can start from: the door's, on the side facing the room it closes.
  std::vector<int> m_starts;
  //! @brief The groups' main paths, up to their centres.
  std::vector<Route> m_routes;
  //! @brief Per lane: the next lane of the main path through it, or kNone.
  std::vector<int> m_next;
  //! @brief Per lane: the previous lane (towards the door) of the line through it, kNone if there is none.
  std::vector<int> m_prev;
  //! @brief Per lane: whether a line runs through it.
  std::vector<bool> m_used;
  //! @brief Per lane: the group whose line runs through it, or kNone. Set once the main paths are final.
  std::vector<int> m_group;
  //! @brief Per lane: whether a branch may still leave the main path there.
  std::vector<bool> m_joinable;
  //! @brief Per cell: whether it is a chosen target.
  std::vector<bool> m_is_target;
  //! @brief Per group index: its targets, starting with its centre; empty for a group without a main path.
  std::array<std::vector<sf::Vector2i>, kMaxGroups> m_targets;
  //! @brief Per cell: the index of the group it is a candidate of, or kNone.
  std::vector<int> m_cell_group;
};

} // namespace Game::Sys::ProcGen

#endif // SRC_SYSTEMS_PROCGEN_UNIVERSITYLEVERROUTER_HPP__
