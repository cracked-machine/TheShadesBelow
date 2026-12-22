#ifndef SRC_SYSTEMS_PROCGEN_UNIVERSITYBUILDINGGENERATOR_HPP__
#define SRC_SYSTEMS_PROCGEN_UNIVERSITYBUILDINGGENERATOR_HPP__

#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ranges>
#include <utility>
#include <vector>

namespace Game::Sprites
{
class SpriteSheet;
}

namespace Game::Sys::ProcGen
{

//! @brief Generates the university scene's building: antechambers linked by corridors, with rooms filling the space around them.
//! @details Generation runs in phases over a per-cell mask of the map:
//!          0. Scene structures. The scene's own walls (the boundary, and the walls of any authored room) are marked, and
//!             every objective cell (levelgen "objective" tile) becomes part of an authored room that nothing below
//!             touches. Each gap in an authored room's wall ring (an open cell next to its interior) is a doorway.
//!          1. Antechambers. The spawn area becomes the first one. Up to Cmp::Persist::UniversityAntechamberMaxCount more
//!             are placed at random, each with an interior area within [Cmp::Persist::UniversityAntechamberMinArea,
//!             Cmp::Persist::UniversityAntechamberMaxArea], kept Cmp::Persist::UniversityAntechamberClearance cells from each
//!             other, the scene's walls, the authored rooms and the approach to their doorways.
//!          2. Corridors, Cmp::Persist::UniversityCorridorWidth cells wide, carved as L-shapes. The spawn antechamber gets
//!             one corridor out of each of its N, E and S sides to the nearest antechamber that way. The others are
//!             joined by a minimum spanning tree over their centres, plus Cmp::Persist::UniversityCorridorExtraLinks
//!             percent extra links to make loops. Every authored room doorway gets a straight stub out of it, then a
//!             corridor to the nearest antechamber that way, so the room is always reachable. Corridors never cross an
//!             authored room: if neither L-shape is clear they are routed around it.
//!          3. Walls. Every cell bordering an antechamber or corridor floor (8-neighbourhood) that is not already a
//!             scene (boundary) wall becomes a wall.
//!          4. Rooms. The space left over is split by straight partition walls into rooms no larger than
//!             Cmp::Persist::UniversityRoomMaxArea; pieces smaller than Cmp::Persist::UniversityRoomMinArea, or too narrow,
//!             and one-cell slivers are walled in. Every room gets a doorway into the corridor/antechamber network or
//!             into an already connected room, plus extra doorways up to Cmp::Persist::UniversityRoomMaxDoorways. A room
//!             no doorway can reach is walled in.
//!          5. Every wall cell becomes a blocking "sprite.university.building.wall.main" wall, with a
//!             "sprite.university.building.wall.cap" in the cell above (same scheme as VillageBuildingGenerator). Walls
//!             and caps are added to the scene's reserved grid.
//!          6. Levers and doors. The authored rooms' doorways are closed with blocking "sprite.university.door" doors
//!             (Cmp::University::Door). Cmp::Persist::UniversityLeverRoomCount random generated rooms are split into
//!             three groups, each with a main path from the central door that its rooms branch off
//!             (Cmp::University::LeverPath, see UniversityLeverRouter). Rooms of the pipes and wires groups each get a
//!             "sprite.university.lever" (Cmp::University::Lever), those of the admin group a "sprite.university.chest"
//!             (Cmp::University::Chest).
//!          The finished rooms are published as a Cmp::University::RoomLayout on a new entity; each authored room gets a room
//!          number after the generated ones, and its interior and doorway cells are flagged as objective.
class UniversityBuildingGenerator : public BaseSystem
{
public:
  //! @brief Construct a new UniversityBuildingGenerator object
  UniversityBuildingGenerator( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
      : BaseSystem( reg, window, sound_bank )
  {
  }

  //! @brief Set the scene-owned grids used by generate().
  //! @param reserved_sm Scene structures: antechambers avoid them, and every wall/cap is added to it.
  //! @param item_sm Ground world items: antechambers avoid them.
  //! @param world_tile_sm World tile lookup: wall cells reuse an existing world tile, new ones are added to it.
  void init( const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &item_sm,
             const PathFinding::SpatialHashGridSharedPtr &world_tile_sm );

  //! @brief Generate the antechambers, the corridors linking them, the rooms around them and all their walls.
  //! @param map_grid_size Map size in grid cells.
  //! @param spawn_cells The player spawn area in grid cells; it becomes the first antechamber's interior.
  //! @param objective_cells Interior cells of the scene's authored rooms (levelgen "objective" tiles), in grid cells.
  void generate( sf::Vector2u map_grid_size, const sf::IntRect &spawn_cells, const std::vector<sf::Vector2i> &objective_cells );

private:
  //! @brief What a mask cell holds. WALL is created dynamiclly as an entity, BOUNDARY uses the scene data, OBJECTIVE is the final objective room.
  enum class CellKind : std::uint8_t { EMPTY, FLOOR, WALL, BOUNDARY, OBJECTIVE };

  //! @brief A gap in a scene-authored room's wall ring.
  struct ObjectiveDoorway
  {
    //! @brief The doorway's cells, in grid cells.
    sf::IntRect cells;
    //! @brief Unit step out of the room, through the doorway.
    sf::Vector2i outward;
  };

  //! @brief A scene-authored objective room.
  struct ObjectiveRoom
  {
    //! @brief Interior bounding box plus its wall ring, in grid cells.
    sf::IntRect outline;
    //! @brief Interior cells, in grid cells.
    std::vector<sf::Vector2i> cells;
    //! @brief Gaps in the wall ring.
    std::vector<ObjectiveDoorway> doorways;
  };

  //! @brief Placement attempts before giving up on reaching the antechamber count.
  static constexpr int kMaxAttempts{ 5000 };
  //! @brief Minimum interior width/height in grid cells, of antechambers and rooms.
  static constexpr int kMinInteriorSide{ 3 };
  //! @brief Maximum ratio between the longer and shorter interior side, to avoid corridor-like antechambers.
  static constexpr int kMaxInteriorSideRatio{ 3 };

  //! @brief m_region value of a cell in no region (walls, empty space).
  static constexpr int kNoRegion{ -1 };
  //! @brief m_region value of the corridor/antechamber network's floor; rooms are numbered from 1.
  static constexpr int kNetworkRegion{ 0 };
  //! @brief Extra cost of a turn when routing a corridor around an authored room, so routes keep to long straight runs.
  static constexpr int kTurnCost{ 8 };

  //! @brief Mark every empty cell holding a scene wall (Cmp::Wall), e.g. the boundary, as BOUNDARY.
  void mark_boundary();

  //! @brief Mark the authored rooms' interiors as OBJECTIVE, and record their outlines and doorways.
  //! @param objective_cells Interior cells of the authored rooms, in grid cells.
  void mark_objective_rooms( const std::vector<sf::Vector2i> &objective_cells );

  //! @brief Place the random antechambers (after the spawn one), recording their outlines and marking their interiors.
  //! @param start_cell The player start cell, kept clear of antechambers.
  void place_antechambers( sf::Vector2i start_cell );

  //! @brief Carve one corridor out of each of the spawn antechamber's N, E and S sides to the nearest antechamber that way.
  void connect_spawn_antechamber();

  //! @brief Join the random antechambers with a minimum spanning tree of corridors, plus extra links for loops.
  void connect_antechambers();

  //! @brief Carve a stub out of every authored room doorway, then a corridor to the nearest antechamber that way.
  void connect_objective_doorways();

  //! @brief The antechamber whose corridor anchor is nearest `from` and lies beyond it along `dir`, else the nearest one
  //!        overall.
  //! @param from Top-left cell of the corridor the link starts from.
  //! @param dir Unit direction the link heads off in.
  //! @param first Index of the first antechamber to consider.
  //! @return The antechamber index, or nullopt if there is none from `first` on.
  [[nodiscard]] std::optional<std::size_t> nearest_antechamber( sf::Vector2i from, sf::Vector2i dir, std::size_t first ) const;

  //! @brief Turn every empty cell bordering a floor cell into a building wall.
  void mark_walls();

  //! @brief Turn the space left over after mark_walls() into rooms with doorways, see the class details.
  //! @return The number of rooms made (excluding any walled in for lack of a doorway).
  std::size_t carve_rooms();

  //! @brief Wall in every empty cell that is one cell wide, or only touches other empty cells diagonally, until none
  //!        is left.
  void remove_slivers();

  //! @brief The 4-connected components of empty cells reachable from `seeds`.
  [[nodiscard]] std::vector<std::vector<sf::Vector2i>> empty_components( const std::vector<sf::Vector2i> &seeds ) const;

  //! @brief Wall off a straight partition line across a region's bounding box, at a random position along its longer
  //!        splittable side, leaving at least kMinInteriorSide cells either side.
  //! @return false if the region is too small to split, or the line missed it.
  bool split_region( const std::vector<sf::Vector2i> &cells );

  //! @brief Open doorways so every room connects to the network, wall in the rooms that can't, then add extra doorways.
  //! @param room_count Rooms are numbered 1..room_count in m_region.
  //! @return The number of rooms walled in for lack of a doorway.
  std::size_t add_doorways( std::size_t room_count );

  //! @brief Create the wall and cap entities of every building wall cell.
  void build_wall_entities();

  //! @brief Create the scene's Cmp::University::RoomLayout from the finished mask, for the visibility mask.
  void publish_room_layout();

  //! @brief Close every authored room doorway, and put levers and chests in Cmp::Persist::UniversityLeverRoomCount random generated
  //!        rooms, each with a line to it from the central door: the doorway nearest the spawn antechamber. Leaves the
  //!        doorways open if none fits, so the authored rooms can always be entered.
  void place_levers_and_doors();

  //! @brief One random cell per generated room that a lever or chest could go in, in random order. Each is reachable from the
  //!        spawn antechamber, not under a wall cap, and has only its own room's floor around it, so a blocked cell there never
  //!        blocks a doorway or splits the room.
  [[nodiscard]] std::vector<sf::Vector2i> lever_candidates() const;

  //! @brief Per cell, row-major: whether it can be reached over the floor from the spawn antechamber, without passing
  //!        through an authored room.
  [[nodiscard]] std::vector<bool> reachable_from_spawn() const;

  //! @brief Turn a cell's world tile into a blocking obstacle with the given sprite, and add it to the reserved grid.
  //! @param sprite_idx Index into the sprite sheet's "sprite_indices".
  //! @return The world tile entity.
  entt::entity add_blocking_tile( sf::Vector2i cell, const Sprites::SpriteSheet &ss, std::size_t sprite_idx );

  //! @brief Log a warning if any authored room cell can't be reached over the floor from the spawn antechamber.
  void verify_objective_reachable() const;

  //! @brief Every objective room's doorways, flattened.
  [[nodiscard]] auto objective_doorways() const
  {
    return m_objective_rooms | std::views::transform( &ObjectiveRoom::doorways ) | std::views::join;
  }

  //! @brief The smallest rect, in grid cells, holding every cell of `cells`.
  static sf::IntRect bounding_box( const std::vector<sf::Vector2i> &cells );

  //! @brief Every cell an antechamber occupies: its outline plus the cap row above its top wall, in grid cells.
  //! @param outline The antechamber outline (wall ring), in grid cells.
  static sf::IntRect footprint_cells( const sf::IntRect &outline );

  //! @brief Whether an interior size keeps the minimum side, the minimum area and the aspect ratio limit.
  static bool is_allowed_interior( sf::Vector2i interior, int min_area );

  //! @brief Whether an antechamber footprint (expanded by m_clearance) avoids the start cell, every placed one, the
  //!        scene walls, the authored rooms and their doorway approaches, and none of its own cells are blocked.
  [[nodiscard]] bool can_place( const sf::IntRect &footprint, sf::Vector2i start_cell ) const;

  //! @brief Whether any cell of `cells` (grid space) is taken by a structure or a world item.
  [[nodiscard]] bool is_area_blocked( const sf::IntRect &cells ) const;

  //! @brief Whether any cell of `cells` (grid space) holds a scene wall (Cmp::Wall), e.g. the boundary wall.
  [[nodiscard]] bool is_wall_within( const sf::IntRect &cells ) const;

  //! @brief Top-left cell of a corridor running through the centre of an antechamber's interior.
  [[nodiscard]] sf::Vector2i corridor_anchor( const sf::IntRect &outline ) const;

  //! @brief Carve a corridor between two corridor anchors: an L-shape, the other L-shape if that one would cross an
  //!        authored room, else a route around it (see route_corridor()).
  //! @param from Top-left cell of the corridor at its start.
  //! @param to Top-left cell of the corridor at its end.
  //! @param horizontal_first Prefer running the horizontal leg from `from` first, else the vertical leg.
  void carve_corridor( sf::Vector2i from, sf::Vector2i to, bool horizontal_first );

  //! @brief The cells of an L-shaped corridor's two legs, see carve_corridor().
  [[nodiscard]] std::array<sf::IntRect, 2> corridor_legs( sf::Vector2i from, sf::Vector2i to, bool horizontal_first ) const;

  //! @brief Find a corridor route between two corridor anchors that keeps every corridor-wide step clear of authored
  //!        rooms (Dijkstra over the anchor cells, with kTurnCost per turn).
  //! @return The anchor cells from `from` to `to`, or empty if there is no route.
  [[nodiscard]] std::vector<sf::Vector2i> route_corridor( sf::Vector2i from, sf::Vector2i to ) const;

  //! @brief Clamp a rect to the cells carve() may turn into floor.
  [[nodiscard]] sf::IntRect carvable( const sf::IntRect &cells ) const;

  //! @brief Whether any cell carve() would turn into floor in `cells` is an authored room's interior or a scene wall.
  [[nodiscard]] bool is_carve_blocked( const sf::IntRect &cells ) const;

  //! @brief Mark every cell of `cells` as floor, keeping one wall cell and a cap row clear of the map edge. Authored
  //!        room interiors and scene walls are never overwritten.
  void carve( const sf::IntRect &cells );

  //! @brief Whether a cell lies inside the map.
  [[nodiscard]] bool in_bounds( sf::Vector2i cell ) const;

  //! @brief Index of `cell` in m_mask and m_region; must be in bounds.
  [[nodiscard]] std::size_t cell_index( sf::Vector2i cell ) const;

  //! @brief Get the mask cell at `cell`; must be in bounds.
  [[nodiscard]] CellKind get_cell( sf::Vector2i cell ) const;

  //! @brief Set the mask cell at `cell`; must be in bounds.
  void set_cell( sf::Vector2i cell, CellKind kind );

  //! @brief Get the world tile entity at a grid cell, creating one if the cell has none.
  entt::entity world_tile_at( sf::Vector2i cell );

  //! @brief Scene-owned reserved grid, see init().
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;
  //! @brief Scene-owned item grid, see init().
  PathFinding::SpatialHashGridWeakPtr m_item_sm;
  //! @brief Scene-owned world tile grid, see init().
  PathFinding::SpatialHashGridWeakPtr m_world_tile_sm;

  //! @brief Map size in grid cells, for the current generate() call.
  sf::Vector2i m_map_size{};
  //! @brief Per-cell mask of the map, row-major, for the current generate() call.
  std::vector<CellKind> m_mask;
  //! @brief Antechamber outlines (wall rings) in grid cells; the spawn antechamber is first.
  std::vector<sf::IntRect> m_antechambers;
  //! @brief Per-cell region id, row-major: kNoRegion, kNetworkRegion or a room number. Set by carve_rooms().
  std::vector<int> m_region;
  //! @brief Per-cell authored room flag, row-major: the interior and doorway cells of every authored room.
  std::vector<bool> m_objective;
  //! @brief The scene-authored objective rooms.
  std::vector<ObjectiveRoom> m_objective_rooms;
  //! @brief Cmp::Persist::UniversityAntechamberClearance for the current generate() call.
  int m_clearance{ 0 };
  //! @brief Cmp::Persist::UniversityCorridorWidth for the current generate() call.
  int m_corridor_width{ 1 };
};

} // namespace Game::Sys::ProcGen

#endif // SRC_SYSTEMS_PROCGEN_UNIVERSITYBUILDINGGENERATOR_HPP__
