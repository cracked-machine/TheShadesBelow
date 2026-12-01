#ifndef SRC_COMPONENTS_VILLAGE_BUILDING_HPP__
#define SRC_COMPONENTS_VILLAGE_BUILDING_HPP__

#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>
#include <entt/entity/entity.hpp>

#include <utility>
#include <vector>

namespace Game::Cmp::Village
{

//! @brief A generated village building, defined geometrically as its wall outline (exterior) in world pixels.
//! @details The base rect is the exterior: the full one-cell wall ring, excluding the cap row drawn above it.
//!          The interior is the floor area inside the wall ring, covered by Building::Floor tiles.
class Building : public sf::FloatRect
{
public:
  //! @brief Tags a building interior floor cell ("sprite.village.path.center"), see Sys::ProcGen::VillageBuildingGenerator.
  //! @details The entity is also a Cmp::PathTile (flat, walkable ground items may be dropped on) and is in the
  //!          scene's reserved grid so later procgen won't repurpose it.
  struct Floor
  {
  };

  //! @brief Construct a new Building object.
  //! @param position Top-left world pixel position of the wall outline.
  //! @param size Pixel dimensions of the wall outline.
  //! @param doorways Top-left world pixel positions of the doorway cells.
  Building( sf::Vector2f position, sf::Vector2f size, std::vector<sf::Vector2f> doorways )
      : sf::FloatRect( position, size ),
        m_doorways( std::move( doorways ) )
  {
  }

  //! @brief Exterior bounds (the full wall outline), in world pixels.
  sf::FloatRect exterior() const { return *this; }

  //! @brief Interior floor bounds (the outline minus the one-cell wall ring), in world pixels.
  sf::FloatRect interior() const { return { position + Constants::kGridSizePxF, size - 2.f * Constants::kGridSizePxF }; }

  //! @brief Exterior bounds (the full wall outline), in grid cells.
  sf::IntRect exterior_cells() const
  {
    return { Utils::Grid::px_to_cell( position ), exterior_size_cells() };
  }

  //! @brief Every cell the building occupies, in grid cells: the wall outline plus the cap row above its top wall.
  sf::IntRect footprint_cells() const
  {
    const sf::IntRect outline = exterior_cells();
    return { { outline.position.x, outline.position.y - 1 }, { outline.size.x, outline.size.y + 1 } };
  }

  //! @brief Interior floor bounds, in grid cells.
  sf::IntRect interior_cells() const { return { exterior_cells().position + sf::Vector2i{ 1, 1 }, interior_size_cells() }; }

  //! @brief Exterior width/height in grid cells.
  sf::Vector2i exterior_size_cells() const { return Utils::Grid::px_to_cell( size ); }

  //! @brief Interior width/height in grid cells.
  sf::Vector2i interior_size_cells() const { return exterior_size_cells() - sf::Vector2i{ 2, 2 }; }

  //! @brief Exterior area in grid cells.
  int exterior_area_cells() const
  {
    const sf::Vector2i cells = exterior_size_cells();
    return cells.x * cells.y;
  }

  //! @brief Interior area in grid cells; the value bounded by Cmp::Persist::VillageBuildingMinArea/MaxArea.
  int interior_area_cells() const
  {
    const sf::Vector2i cells = interior_size_cells();
    return cells.x * cells.y;
  }

  //! @brief Top-left world pixel positions of the doorway cells (1 or 2).
  std::vector<sf::Vector2f> m_doorways;
  //! @brief Wall entities (world tiles made into obstacles) forming the outline.
  std::vector<entt::entity> m_wall_entities;
  //! @brief Cap entities drawn in the cell above each wall cell.
  std::vector<entt::entity> m_cap_entities;
  //! @brief Floor entities (Building::Floor) covering the interior.
  std::vector<entt::entity> m_floor_entities;
};

} // namespace Game::Cmp::Village

#endif // SRC_COMPONENTS_VILLAGE_BUILDING_HPP__
