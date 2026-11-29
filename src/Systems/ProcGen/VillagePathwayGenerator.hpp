#ifndef SRC_SYSTEMS_PROCGEN_VILLAGEPATHWAYGENERATOR_HPP__
#define SRC_SYSTEMS_PROCGEN_VILLAGEPATHWAYGENERATOR_HPP__

#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/System/Vector2.hpp>

#include <vector>

namespace Game::Sys::ProcGen
{

//! @brief Lays pathways ("sprite.village.path.*") between every pair of neighbouring village buildings.
//! @details Run after VillageBuildingGenerator. The path network follows the Voronoi ridges of the buildings: the
//!          cells equidistant between two neighbouring buildings (the scene's boundary wall competes for space, but
//!          building/boundary ridges are not paths). Every doorway and the player start cell are then routed onto the
//!          network with a noise-weighted Dijkstra search, and any disconnected part of the network is joined to the
//!          rest, so everything is reachable. Path width ebbs and flows smoothly across the map between
//!          Cmp::Persist::VillagePathMinWidth and Cmp::Persist::VillagePathMaxWidth, tapering to one cell at doorways.
//!          Paths never cover structures, world items or building interiors, except that doorway cells are always
//!          paved (an east/west doorway holds the cap of the wall below it). Every path cell gets its own entity
//!          (a Cmp::PathTile plus Cmp::Village::Path) which is added to the scene's reserved grid.
class VillagePathwayGenerator : public BaseSystem
{
public:
  //! @brief Construct a new VillagePathwayGenerator object
  VillagePathwayGenerator( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
      : BaseSystem( reg, window, sound_bank )
  {
  }

  //! @brief Set the scene-owned grids used by generate().
  //! @param reserved_sm Scene structures: paths avoid them, and every path cell is added to it.
  //! @param item_sm Ground world items: paths avoid them.
  void init( const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &item_sm );

  //! @brief Generate the pathways between the existing Cmp::Village::Building entities.
  //! @param map_grid_size Map size in grid cells; paths stay inside it.
  void generate( sf::Vector2u map_grid_size );

private:
  //! @brief Upper bound of the random extra cost per cell (before smoothing) that makes doorway routes meander.
  static constexpr int kNoiseCost{ 8 };
  //! @brief Spacing in grid cells of the width noise lattice: roughly how far a path runs before its width changes.
  static constexpr int kWidthNoiseSpacing{ 8 };

  //! @brief Whether a cell lies inside the map.
  [[nodiscard]] bool in_bounds( sf::Vector2i cell ) const;

  //! @brief Row-major index of an in-bounds cell into the per-cell grids.
  [[nodiscard]] int index( sf::Vector2i cell ) const;

  //! @brief Cell of a row-major index, see index().
  [[nodiscard]] sf::Vector2i cell_of( int idx ) const;

  //! @brief Per-cell flag: true where a path must not go (structures, world items, building interiors); doorway
  //!        cells are always false.
  [[nodiscard]] std::vector<bool> make_blocked_grid() const;

  //! @brief Per-cell step cost: smoothed random noise, so routes bend gently instead of running straight.
  [[nodiscard]] std::vector<float> make_cost_grid() const;

  //! @brief Per-cell path width in [min_width, max_width]: bilinear value noise, so width changes smoothly.
  [[nodiscard]] std::vector<int> make_width_grid( int min_width, int max_width ) const;

  //! @brief Per-cell flag: true on the unblocked cells where two buildings' nearest-cell regions meet,
  //!        i.e. the line equidistant between neighbouring buildings. Ridges are two cells thick, centred on it.
  [[nodiscard]] std::vector<bool> make_ridge_grid( const std::vector<bool> &blocked ) const;

  //! @brief The nearest unblocked cell to `cell` (breadth-first), or `cell` itself if no cell is free.
  [[nodiscard]] sf::Vector2i nearest_free( sf::Vector2i cell, const std::vector<bool> &blocked ) const;

  //! @brief Cheapest route from any of `from` to any cell flagged in `targets` (Dijkstra, 4-connected).
  //! @return The route from its start cell up to (and including) the first target cell reached; empty if unreachable.
  [[nodiscard]] std::vector<sf::Vector2i> route_to( const std::vector<sf::Vector2i> &from, const std::vector<bool> &blocked,
                                                    const std::vector<float> &cost, const std::vector<bool> &targets ) const;

  //! @brief Per-cell 4-connected component id of the cells flagged in `network`, -1 elsewhere.
  //! @param component_count Set to the number of components found.
  [[nodiscard]] std::vector<int> label_components( const std::vector<bool> &network, int &component_count ) const;

  //! @brief Paint a square brush (corners trimmed when `width >= 4`) centred on `cell`, skipping blocked cells.
  void paint_brush( sf::Vector2i cell, int width, const std::vector<bool> &blocked, std::vector<bool> &path_cells ) const;

  //! @brief Create one path entity per painted cell and add it to the reserved grid.
  //! @details A cell with exactly one non-path 4-neighbour (or the map edge), on a path at least two cells wide
  //!          (both diagonals behind the open side are path), gets a random variant of that side's
  //!          "sprite.village.path.<north|east|south|west>" sheet; every other cell, including every cell of a
  //!          one-wide path, a "sprite.village.path.center" one.
  //! @param center_cells Cells that always get a center tile (the cell just outside each doorway).
  //! @return The number of entities created.
  int create_path_entities( const std::vector<bool> &path_cells, const std::vector<bool> &center_cells );

  //! @brief Scene-owned reserved grid, see init().
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;
  //! @brief Scene-owned item grid, see init().
  PathFinding::SpatialHashGridWeakPtr m_item_sm;
  //! @brief Map width in grid cells, set by generate().
  int m_map_w{ 0 };
  //! @brief Map height in grid cells, set by generate().
  int m_map_h{ 0 };
};

} // namespace Game::Sys::ProcGen

#endif // SRC_SYSTEMS_PROCGEN_VILLAGEPATHWAYGENERATOR_HPP__
