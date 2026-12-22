#ifndef SRC_SYSTEMS_PROCGEN_UNIVERSITYBUILDINGGENERATOR_HPP__
#define SRC_SYSTEMS_PROCGEN_UNIVERSITYBUILDINGGENERATOR_HPP__

#include <Components/University/StructureBase.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <utility>
#include <vector>

namespace Game::Sprites
{
class SpriteSheet;
}

namespace Game::Sys::ProcGen
{

//! @brief Generates the university scene's building: antechambers linked by corridors, with rooms filling the space around them.
//! @details Each structure is recorded as a component on its own entity as it's made, as the crypt does: a
//!          Cmp::University::Antechamber, Cmp::University::CorridorBlock (one per corridor cell), Cmp::University::Room or
//!          Cmp::University::ObjectiveRoom, each holding its own doorways. Generation runs in phases over a per-cell mask
//!          of the map:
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
//!          Each structure entity (Cmp::University::Antechamber, CorridorBlock, Room, ObjectiveRoom) and each wall, cap
//!          and scene wall entity is added to the building grid at its cells, for Utils::University's lookups. A second
//!          generate() call replaces the structures of the first.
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
  //! @param building_sm The building's structure and wall entities, by cell; cleared and refilled by generate().
  void init(
      const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &item_sm,
      const PathFinding::SpatialHashGridSharedPtr &world_tile_sm, const PathFinding::SpatialHashGridSharedPtr &building_sm
  );

  //! @brief Generate the antechambers, the corridors linking them, the rooms around them and all their walls.
  //! @param map_grid_size Map size in grid cells.
  //! @param spawn_cells The player spawn area in grid cells; it becomes the first antechamber's interior.
  //! @param objective_cells Interior cells of the scene's authored rooms (levelgen "objective" tiles), in grid cells.
  void generate( sf::Vector2u map_grid_size, const sf::IntRect &spawn_cells, const std::vector<sf::Vector2i> &objective_cells );

private:
  //! @brief What a mask cell holds. WALL is created dynamically as an entity, BOUNDARY uses the scene data, OBJECTIVE is the final objective room.
  enum class CellKind : std::uint8_t { EMPTY, FLOOR, WALL, BOUNDARY, OBJECTIVE };

  //! @brief A gap in a structure's walls.
  using Doorway = Cmp::University::StructureBase::Doorway;

  //! @brief Placement attempts before giving up on reaching the antechamber count.
  static constexpr int kMaxAttempts{ 5000 };
  //! @brief Minimum interior width/height in grid cells, of antechambers and rooms.
  static constexpr int kMinInteriorSide{ 3 };
  //! @brief Maximum ratio between the longer and shorter interior side, to avoid corridor-like antechambers.
  static constexpr int kMaxInteriorSideRatio{ 3 };

  //! @brief Extra cost of a turn when routing a corridor around an authored room, so routes keep to long straight runs.
  static constexpr int kTurnCost{ 8 };

  //! @brief Read the generation settings, clear the per-call state and destroy the structures of any earlier call, ready
  //!        for a map of the given size.
  void reset( sf::Vector2u map_grid_size );

  //! @brief A uniform random int in [lo, hi], from the generator seeded by reset(); hi below lo gives lo.
  int roll( int lo, int hi );

  //! @brief Mark every empty cell holding a scene wall (Cmp::Wall), e.g. the boundary, as BOUNDARY.
  void mark_boundary();

  //! @brief Mark the authored rooms' interiors as OBJECTIVE, and create a Cmp::University::ObjectiveRoom for each, with its
  //!        doorways.
  //! @param objective_cells Interior cells of the authored rooms, in grid cells.
  void mark_objective_rooms( const std::vector<sf::Vector2i> &objective_cells );

  //! @brief Place the random antechambers (after the spawn one), creating a Cmp::University::Antechamber for each and
  //!        carving its interior.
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
  //! @param include_spawn Whether the spawn antechamber may be picked.
  //! @return The antechamber's outline, or nullopt if there is none to pick.
  [[nodiscard]] std::optional<sf::IntRect> nearest_antechamber( sf::Vector2i from, sf::Vector2i dir, bool include_spawn ) const;

  //! @brief Every antechamber's outline (interior plus wall ring), in grid cells, in the order they were placed: the spawn
  //!        antechamber first.
  [[nodiscard]] std::vector<sf::IntRect> antechamber_outlines() const;

  //! @brief Every component of type T, in the order they were created (entt views iterate newest first). The pointers
  //!        stay valid until the next T is created.
  template <typename T>
  [[nodiscard]] std::vector<const T *> in_creation_order() const;

  //! @brief A new corridor id, for the Cmp::University::CorridorBlock cells of the next corridor carved.
  unsigned int new_corridor();

  //! @brief Turn every empty cell bordering a floor cell into a building wall.
  void mark_walls();

  //! @brief Turn the space left over after mark_walls() into rooms with doorways, see the class details.
  //! @return The number of rooms made (excluding any walled in for lack of a doorway).
  std::size_t carve_rooms();

  //! @brief Wall in every empty cell within `area` that is one cell wide, or only touches other empty cells
  //!        diagonally, until none is left.
  //! @param area The cells to check, in grid cells; clamped to the map.
  void remove_slivers( const sf::IntRect &area );

  //! @brief The 4-connected components of empty cells reachable from `seeds`.
  [[nodiscard]] std::vector<std::vector<sf::Vector2i>> empty_components( const std::vector<sf::Vector2i> &seeds ) const;

  //! @brief Wall off a straight partition line across a region's bounding box, at a random position along its longer
  //!        splittable side, leaving at least kMinInteriorSide cells either side.
  //! @param cells A 4-connected region, so the line always crosses it.
  //! @return false if the region is too small to split.
  bool split_region( const std::vector<sf::Vector2i> &cells );

  //! @brief Open doorways so every room connects to the network, wall in the rooms that can't, then add extra doorways.
  //!        Each doorway opened is added to the doorways of the room(s) it opens into; a walled in room's entity is
  //!        destroyed.
  //! @param rooms The Cmp::University::Room entities, indexed by Room::id.
  //! @return The number of rooms walled in for lack of a doorway.
  std::size_t add_doorways( const std::vector<entt::entity> &rooms );

  //! @brief Per cell, row-major: the Room::id of the generated room holding it, else std::nullopt.
  [[nodiscard]] std::vector<std::optional<std::size_t>> room_grid() const;

  //! @brief Add an entity to the building grid at a cell (a no-op without the grid).
  void add_to_building_grid( entt::entity e, sf::Vector2i cell );
  //! @brief Add an entity to the building grid at each FLOOR cell of a rect.
  void add_floor_to_building_grid( entt::entity e, const sf::IntRect &cells );
  //! @brief Remove an entity from the building grid at a cell (a no-op without the grid).
  void remove_from_building_grid( entt::entity e, sf::Vector2i cell );

  //! @brief Create the wall and cap entities of every building wall cell.
  void build_wall_entities();

  //! @brief Close every authored room doorway, and put levers and chests in Cmp::Persist::UniversityLeverRoomCount random generated
  //!        rooms, each with a line to it from the central door: the doorway nearest the spawn antechamber. Leaves the
  //!        doorways open if none fits, so the authored rooms can always be entered.
  void place_levers_and_doors();

  //! @brief One random cell per generated room that a lever or chest could go in, in random order. Each is reachable from the
  //!        spawn antechamber, not under a wall cap, and has only its own room's floor around it, so a blocked cell there never
  //!        blocks a doorway or splits the room.
  [[nodiscard]] std::vector<sf::Vector2i> lever_candidates();

  //! @brief Per cell, row-major: whether it can be reached over the floor from the spawn antechamber, without passing
  //!        through an authored room.
  [[nodiscard]] std::vector<bool> reachable_from_spawn() const;

  //! @brief Turn a cell's world tile into a blocking obstacle with the given sprite, and add it to the reserved grid.
  //! @param sprite_idx Index into the sprite sheet's "sprite_indices".
  //! @return The world tile entity.
  entt::entity add_blocking_tile( sf::Vector2i cell, const Sprites::SpriteSheet &ss, std::size_t sprite_idx );

  //! @brief Log a warning if any authored room cell can't be reached over the floor from the spawn antechamber.
  void verify_objective_reachable() const;

  //! @brief Every authored room's doorways, flattened, in the order the rooms were created.
  [[nodiscard]] std::vector<Doorway> objective_doorways() const;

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

  //! @brief Whether a cell holds a scene wall (Cmp::Wall) in the given reserved grid.
  [[nodiscard]] bool has_scene_wall( const PathFinding::SpatialHashGrid &reserved_sm, sf::Vector2i cell ) const;

  //! @brief Top-left cell of a corridor running through the centre of an antechamber's interior.
  [[nodiscard]] sf::Vector2i corridor_anchor( const sf::IntRect &outline ) const;

  //! @brief Carve a corridor between two corridor anchors: an L-shape, the other L-shape if that one would cross an
  //!        authored room, else a route around it (see route_corridor()).
  //! @param from Top-left cell of the corridor at its start.
  //! @param to Top-left cell of the corridor at its end.
  //! @param horizontal_first Prefer running the horizontal leg from `from` first, else the vertical leg.
  //! @param corridor_id The corridor the carved cells belong to, see carve().
  void carve_corridor( sf::Vector2i from, sf::Vector2i to, bool horizontal_first, unsigned int corridor_id );

  //! @brief The cells of an L-shaped corridor's two legs, see carve_corridor().
  [[nodiscard]] std::array<sf::IntRect, 2> corridor_legs( sf::Vector2i from, sf::Vector2i to, bool horizontal_first ) const;

  //! @brief Find a corridor route between two corridor anchors that keeps every corridor-wide step clear of authored
  //!        rooms (Dijkstra over the anchor cells, with kTurnCost per turn).
  //! @return The anchor cells from `from` to `to`, or empty if there is no route.
  [[nodiscard]] std::vector<sf::Vector2i> route_corridor( sf::Vector2i from, sf::Vector2i to ) const;

  //! @brief Whether a wall cap is drawn over a cell: every building wall draws its cap over the cell above it.
  [[nodiscard]] bool is_capped( sf::Vector2i cell ) const;

  //! @brief Whether a cell kind is authored by the scene (an authored room's interior or a scene wall), so carve()
  //!        never overwrites it and corridors never cross it.
  static bool is_protected( CellKind kind );

  //! @brief Clamp a rect to the cells carve() may turn into floor.
  [[nodiscard]] sf::IntRect carvable( const sf::IntRect &cells ) const;

  //! @brief Whether any cell carve() would turn into floor in `cells` is an authored room's interior or a scene wall.
  [[nodiscard]] bool is_carve_blocked( const sf::IntRect &cells ) const;

  //! @brief Mark every empty cell of `cells` as floor, keeping one wall cell and a cap row clear of the map edge. Floor,
  //!        authored room interiors and scene walls are left as they are.
  //! @param corridor_id If set, each cell turned into floor also gets a Cmp::University::CorridorBlock of this corridor.
  void carve( const sf::IntRect &cells, std::optional<unsigned int> corridor_id = std::nullopt );

  //! @brief Whether a cell lies inside the map.
  [[nodiscard]] bool in_bounds( sf::Vector2i cell ) const;

  //! @brief Index of `cell` in m_mask and the other per-cell grids; must be in bounds.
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
  //! @brief Scene-owned building grid, see init().
  PathFinding::SpatialHashGridWeakPtr m_building_sm;

  //! @brief Map size in grid cells, for the current generate() call.
  sf::Vector2i m_map_size;
  //! @brief Per-cell mask of the map, row-major, for the current generate() call.
  std::vector<CellKind> m_mask;
  //! @brief The number of corridors carved in the current generate() call, see new_corridor().
  unsigned int m_corridor_count{ 0 };
  //! @brief Cmp::Persist::UniversityAntechamberClearance for the current generate() call.
  int m_clearance{ 0 };
  //! @brief Cmp::Persist::UniversityCorridorWidth for the current generate() call.
  int m_corridor_width{ 1 };
  //! @brief The random generator for the current generate() call, seeded by reset() (from the global seed, if set).
  std::mt19937 m_rng;
};

} // namespace Game::Sys::ProcGen

#endif // SRC_SYSTEMS_PROCGEN_UNIVERSITYBUILDINGGENERATOR_HPP__
