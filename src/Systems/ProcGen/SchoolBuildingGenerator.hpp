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

//! @brief Generates the school scene's building: randomly sized rooms, then corridors linking them.
//! @details Generation runs in three passes over a per-cell mask of the map:
//!          1. Rooms. The spawn area becomes the first room. Up to Cmp::Persist::SchoolRoomMaxCount more rooms are
//!             placed at random, each with an interior area within [Cmp::Persist::SchoolRoomMinArea,
//!             Cmp::Persist::SchoolRoomMaxArea], kept Cmp::Persist::SchoolRoomClearance cells from each other and the
//!             scene's boundary wall.
//!          2. Corridors, Cmp::Persist::SchoolCorridorWidth cells wide, carved as L-shapes. The spawn room gets one
//!             corridor out of each of its N, E and S sides to the nearest room that way. The other rooms are joined
//!             by a minimum spanning tree over their centres, plus Cmp::Persist::SchoolCorridorExtraLinks percent
//!             extra links to make loops.
//!          3. Walls. Every cell bordering a room or corridor floor (8-neighbourhood) that is not already a boundary
//!             wall becomes a blocking "sprite.school.building.wall.main" wall, with a
//!             "sprite.school.building.wall.cap" in the cell above (same scheme as VillageBuildingGenerator).
//!             Doorways are wherever a corridor meets a room. Walls and caps are added to the scene's reserved grid.
class SchoolBuildingGenerator : public BaseSystem
{
public:
  //! @brief Construct a new SchoolBuildingGenerator object
  SchoolBuildingGenerator( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
      : BaseSystem( reg, window, sound_bank )
  {
  }

  //! @brief Set the scene-owned grids used by generate().
  //! @param reserved_sm Scene structures: rooms avoid them, and every wall/cap is added to it.
  //! @param item_sm Ground world items: rooms avoid them.
  //! @param world_tile_sm World tile lookup: wall cells reuse an existing world tile, new ones are added to it.
  void init( const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &item_sm,
             const PathFinding::SpatialHashGridSharedPtr &world_tile_sm );

  //! @brief Generate the rooms, the corridors linking them and their walls.
  //! @param map_grid_size Map size in grid cells.
  //! @param spawn_cells The player spawn area in grid cells; it becomes the first room's interior.
  void generate( sf::Vector2u map_grid_size, const sf::IntRect &spawn_cells );

private:
  //! @brief What a mask cell holds.
  enum class CellKind : std::uint8_t { EMPTY, FLOOR, WALL };

  //! @brief Placement attempts before giving up on reaching the room count.
  static constexpr int kMaxAttempts{ 5000 };
  //! @brief Minimum interior width/height in grid cells.
  static constexpr int kMinInteriorSide{ 3 };
  //! @brief Maximum ratio between the longer and shorter interior side, to avoid corridor-like rooms.
  static constexpr int kMaxInteriorSideRatio{ 3 };

  //! @brief Place the random rooms (after the spawn room), recording their outlines and marking their interiors.
  //! @param start_cell The player start cell, kept clear of rooms.
  void place_rooms( sf::Vector2i start_cell );

  //! @brief Carve one corridor out of each of the spawn room's N, E and S sides to the nearest room that way.
  void connect_spawn_room();

  //! @brief Join the random rooms with a minimum spanning tree of corridors, plus extra links for loops.
  void connect_rooms();

  //! @brief Turn every empty cell bordering a floor cell into a wall, then create the wall/cap entities.
  void build_walls();

  //! @brief Every cell a room occupies: its outline plus the cap row above its top wall, in grid cells.
  //! @param outline The room outline (wall ring), in grid cells.
  static sf::IntRect footprint_cells( const sf::IntRect &outline );

  //! @brief Whether an interior size keeps the minimum side, the minimum area and the aspect ratio limit.
  static bool is_allowed_interior( sf::Vector2i interior, int min_area );

  //! @brief Whether a room footprint (expanded by m_clearance) avoids the start cell, every placed room and the
  //!        boundary walls, and none of its own cells are blocked.
  [[nodiscard]] bool can_place( const sf::IntRect &footprint, sf::Vector2i start_cell ) const;

  //! @brief Whether any cell of `cells` (grid space) is taken by a structure or a world item.
  [[nodiscard]] bool is_area_blocked( const sf::IntRect &cells ) const;

  //! @brief Whether any cell of `cells` (grid space) holds a scene wall (Cmp::Wall), e.g. the boundary wall.
  [[nodiscard]] bool is_wall_within( const sf::IntRect &cells ) const;

  //! @brief Top-left cell of a corridor running through the centre of a room's interior.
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
  //! @brief Room outlines (wall rings) in grid cells; the spawn room is first.
  std::vector<sf::IntRect> m_rooms;
  //! @brief Cmp::Persist::SchoolRoomClearance for the current generate() call.
  int m_clearance{ 0 };
  //! @brief Cmp::Persist::SchoolCorridorWidth for the current generate() call.
  int m_corridor_width{ 1 };
};

} // namespace Game::Sys::ProcGen

#endif // SRC_SYSTEMS_PROCGEN_SCHOOLBUILDINGGENERATOR_HPP__
