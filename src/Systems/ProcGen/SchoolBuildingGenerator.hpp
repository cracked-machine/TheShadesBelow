#ifndef SRC_SYSTEMS_PROCGEN_SCHOOLBUILDINGGENERATOR_HPP__
#define SRC_SYSTEMS_PROCGEN_SCHOOLBUILDINGGENERATOR_HPP__

#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstdint>
#include <utility>
#include <vector>

namespace Game::Sys::ProcGen
{

//! @brief Generates the school scene's building: antechambers linked by corridors, with rooms filling the space around them.
//! @details Generation runs in phases over a per-cell mask of the map:
//!          1. Antechambers. The spawn area becomes the first one. Up to Cmp::Persist::SchoolAntechamberMaxCount more
//!             are placed at random, each with an interior area within [Cmp::Persist::SchoolAntechamberMinArea,
//!             Cmp::Persist::SchoolAntechamberMaxArea], kept Cmp::Persist::SchoolAntechamberClearance cells from each
//!             other and the scene's boundary wall.
//!          2. Corridors, Cmp::Persist::SchoolCorridorWidth cells wide, carved as L-shapes. The spawn antechamber gets
//!             one corridor out of each of its N, E and S sides to the nearest antechamber that way. The others are
//!             joined by a minimum spanning tree over their centres, plus Cmp::Persist::SchoolCorridorExtraLinks
//!             percent extra links to make loops.
//!          3. Walls. Every cell bordering an antechamber or corridor floor (8-neighbourhood) that is not already a
//!             scene (boundary) wall becomes a wall.
//!          4. Rooms. The space left over is split by straight partition walls into rooms no larger than
//!             Cmp::Persist::SchoolRoomMaxArea; pieces smaller than Cmp::Persist::SchoolRoomMinArea, or too narrow,
//!             and one-cell slivers are walled in. Every room gets a doorway into the corridor/antechamber network or
//!             into an already connected room, plus extra doorways up to Cmp::Persist::SchoolRoomMaxDoorways. A room
//!             no doorway can reach is walled in.
//!          5. Every wall cell becomes a blocking "sprite.school.building.wall.main" wall, with a
//!             "sprite.school.building.wall.cap" in the cell above (same scheme as VillageBuildingGenerator). Walls
//!             and caps are added to the scene's reserved grid.
//!          The finished rooms are published as a Cmp::School::RoomLayout on a new entity.
class SchoolBuildingGenerator : public BaseSystem
{
public:
  //! @brief Construct a new SchoolBuildingGenerator object
  SchoolBuildingGenerator( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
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
  void generate( sf::Vector2u map_grid_size, const sf::IntRect &spawn_cells );

private:
  //! @brief What a mask cell holds. WALL is a building wall (gets an entity), SCENE_WALL a wall from the scene data (e.g.
  //! the boundary), which already exists.
  enum class CellKind : std::uint8_t { EMPTY, FLOOR, WALL, SCENE_WALL };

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

  //! @brief Place the random antechambers (after the spawn one), recording their outlines and marking their interiors.
  //! @param start_cell The player start cell, kept clear of antechambers.
  void place_antechambers( sf::Vector2i start_cell );

  //! @brief Carve one corridor out of each of the spawn antechamber's N, E and S sides to the nearest antechamber that way.
  void connect_spawn_antechamber();

  //! @brief Join the random antechambers with a minimum spanning tree of corridors, plus extra links for loops.
  void connect_antechambers();

  //! @brief Mark the scene's own walls, then turn every empty cell bordering a floor cell into a building wall.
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

  //! @brief Create the scene's Cmp::School::RoomLayout from the finished mask, for the visibility mask.
  void publish_room_layout();

  //! @brief The smallest rect, in grid cells, holding every cell of `cells`.
  static sf::IntRect bounding_box( const std::vector<sf::Vector2i> &cells );

  //! @brief Every cell an antechamber occupies: its outline plus the cap row above its top wall, in grid cells.
  //! @param outline The antechamber outline (wall ring), in grid cells.
  static sf::IntRect footprint_cells( const sf::IntRect &outline );

  //! @brief Whether an interior size keeps the minimum side, the minimum area and the aspect ratio limit.
  static bool is_allowed_interior( sf::Vector2i interior, int min_area );

  //! @brief Whether an antechamber footprint (expanded by m_clearance) avoids the start cell, every placed one and the
  //!        boundary walls, and none of its own cells are blocked.
  [[nodiscard]] bool can_place( const sf::IntRect &footprint, sf::Vector2i start_cell ) const;

  //! @brief Whether any cell of `cells` (grid space) is taken by a structure or a world item.
  [[nodiscard]] bool is_area_blocked( const sf::IntRect &cells ) const;

  //! @brief Whether any cell of `cells` (grid space) holds a scene wall (Cmp::Wall), e.g. the boundary wall.
  [[nodiscard]] bool is_wall_within( const sf::IntRect &cells ) const;

  //! @brief Top-left cell of a corridor running through the centre of an antechamber's interior.
  [[nodiscard]] sf::Vector2i corridor_anchor( const sf::IntRect &outline ) const;

  //! @brief Carve an L-shaped corridor between two corridor anchors.
  //! @param from Top-left cell of the corridor at its start.
  //! @param to Top-left cell of the corridor at its end.
  //! @param horizontal_first Run the horizontal leg from `from` first, else the vertical leg.
  void carve_corridor( sf::Vector2i from, sf::Vector2i to, bool horizontal_first );

  //! @brief Mark every cell of `cells` as floor, keeping one wall cell and a cap row clear of the map edge.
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
  //! @brief Cmp::Persist::SchoolAntechamberClearance for the current generate() call.
  int m_clearance{ 0 };
  //! @brief Cmp::Persist::SchoolCorridorWidth for the current generate() call.
  int m_corridor_width{ 1 };
};

} // namespace Game::Sys::ProcGen

#endif // SRC_SYSTEMS_PROCGEN_SCHOOLBUILDINGGENERATOR_HPP__
