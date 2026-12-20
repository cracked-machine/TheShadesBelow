#ifndef SRC_SYSTEMS_PROCGEN_VILLAGEBUILDINGGENERATOR_HPP__
#define SRC_SYSTEMS_PROCGEN_VILLAGEBUILDINGGENERATOR_HPP__

#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

namespace Game::Sys::ProcGen
{

//! @brief Generates randomly placed, randomly sized building outlines for the village scene.
//! @details Each building is a rectangular one-cell wall ring ("sprite.village.building.wall.main") around an interior
//!          whose cell count lies within [Cmp::Persist::VillageBuildingMinArea, Cmp::Persist::VillageBuildingMaxArea].
//!          It has 1 or 2 doorways, each a single empty cell on a different side. A "sprite.village.building.wall.cap"
//!          is drawn in the cell above every wall cell. Walls are blocking obstacles
//!          (same scheme as CryptSystem's room walls). Every interior cell gets a "sprite.village.path.center" floor
//!          entity (Cmp::PathTile plus Cmp::Village::Building::Floor). Walls, caps and floors are added to the scene's
//!          reserved grid. Each building also gets its own entity with a Cmp::Village::Building recording its bounds,
//!          doorways and wall/cap/floor entities.
class VillageBuildingGenerator : public BaseSystem
{
public:
  //! @brief Construct a new VillageBuildingGenerator object
  VillageBuildingGenerator( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
      : BaseSystem( reg, window, sound_bank )
  {
  }

  //! @brief Set the scene-owned grids used by generate().
  //! @param reserved_sm Scene structures: buildings avoid them, and every wall/cap is added to it.
  //! @param item_sm Ground world items: buildings avoid them.
  //! @param world_tile_sm World tile lookup: wall cells reuse an existing world tile, new ones are added to it.
  void init( const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &item_sm,
             const PathFinding::SpatialHashGridSharedPtr &world_tile_sm );

  //! @brief Place up to Cmp::Persist::VillageBuildingMaxCount buildings (fewer if placement attempts run out).
  //! @param map_grid_size Map size in grid cells; buildings (including their top-row caps) stay inside it.
  void generate( sf::Vector2u map_grid_size );

  //! @brief Mark the building furthest to the right as the university, after generate(), before the pathways are laid.
  //! @details One of its existing doorways (the one nearest Dr Knox) becomes the university doorway: the building entity
  //!          gets a Cmp::Village::UniversityEntrance, and a blocking "sprite.village.university.sign.complete" is placed on the ground
  //!          outside the wall, beside the doorway (left/right of it in a horizontal wall, above/below it in a vertical
  //!          wall). The sign is added to the reserved grid, so the pathways route around it.
  //! @param map_grid_size Map size in grid cells; the sign stays inside it.
  void mark_university( sf::Vector2u map_grid_size );

private:
  //! @brief Placement attempts before giving up on reaching the building count.
  static constexpr int kMaxAttempts{ 5000 };
  //! @brief Minimum interior width/height in grid cells, so every side has a non-corner doorway cell.
  static constexpr int kMinInteriorSide{ 3 };
  //! @brief Maximum ratio between the longer and shorter interior side, to avoid corridor-like buildings.
  static constexpr int kMaxInteriorSideRatio{ 3 };

  //! @brief Every cell a building would occupy: its outline plus the cap row above its top wall, in grid cells.
  //! @param origin Top-left cell of the building outline.
  //! @param interior Interior width/height in grid cells (the outline adds a one-cell wall ring).
  static sf::IntRect footprint_cells( sf::Vector2i origin, sf::Vector2i interior );

  //! @brief Whether an interior size keeps the minimum side, the minimum area and the aspect ratio limit.
  //! @param interior Interior width/height in grid cells.
  //! @param min_area Minimum interior cell count (Cmp::Persist::VillageBuildingMinArea).
  static bool is_allowed_interior( sf::Vector2i interior, int min_area );

  //! @brief Whether a building footprint can be placed: it (expanded by `clearance`) must not cover the player start
  //!        cell, touch any existing Cmp::Village::Building footprint or any scene boundary wall (Cmp::Wall),
  //!        and none of its cells may be blocked.
  //! @param footprint Building footprint in grid cells, see footprint_cells().
  //! @param clearance Minimum gap in grid cells to other buildings, the boundary walls and the player start cell.
  //! @param start_cell The player start cell, kept clear of buildings.
  [[nodiscard]] bool can_place( const sf::IntRect &footprint, int clearance, sf::Vector2i start_cell ) const;

  //! @brief Whether any cell of `cells` (grid space) is taken by a structure or a world item.
  [[nodiscard]] bool is_area_blocked( const sf::IntRect &cells ) const;

  //! @brief Whether any cell of `cells` (grid space) holds a scene wall (Cmp::Wall), e.g. the boundary wall.
  [[nodiscard]] bool is_wall_within( const sf::IntRect &cells ) const;

  //! @brief Create the walls (and caps) of one building outline, leaving its doorway cells empty, plus its
  //!        Cmp::Village::Building entity.
  //! @param outline The building outline (wall ring), in grid cells.
  void build( const sf::IntRect &outline );

  //! @brief Get the world tile entity at a grid cell, creating one if the cell has none.
  entt::entity world_tile_at( sf::Vector2i cell );

  //! @brief Scene-owned reserved grid, see init().
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;
  //! @brief Scene-owned item grid, see init().
  PathFinding::SpatialHashGridWeakPtr m_item_sm;
  //! @brief Scene-owned world tile grid, see init().
  PathFinding::SpatialHashGridWeakPtr m_world_tile_sm;
};

} // namespace Game::Sys::ProcGen

#endif // SRC_SYSTEMS_PROCGEN_VILLAGEBUILDINGGENERATOR_HPP__
