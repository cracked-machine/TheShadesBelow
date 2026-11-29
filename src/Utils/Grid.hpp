#ifndef SRC_UTILS_GRID_HPP__
#define SRC_UTILS_GRID_HPP__

#include <Utils/Constants.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <cmath>

//! @brief Conversions between grid cells and world pixels (one cell is Constants::kGridSizePxF).
namespace Game::Utils::Grid
{

//! @brief Convert a grid position or grid size to pixels.
//! @param cell A grid cell (giving its top-left world pixel position) or a size in grid cells.
[[nodiscard]] inline sf::Vector2f cell_to_px( sf::Vector2i cell )
{
  return { static_cast<float>( cell.x ) * Constants::kGridSizePxF.x, static_cast<float>( cell.y ) * Constants::kGridSizePxF.y };
}

//! @brief Convert a rect in grid cells to world pixels.
[[nodiscard]] inline sf::FloatRect cell_to_px( const sf::IntRect &cells ) { return { cell_to_px( cells.position ), cell_to_px( cells.size ) }; }

//! @brief The grid cell containing a world pixel position.
[[nodiscard]] inline sf::Vector2i px_to_cell( sf::Vector2f px )
{
  return { static_cast<int>( std::floor( px.x / Constants::kGridSizePxF.x ) ), static_cast<int>( std::floor( px.y / Constants::kGridSizePxF.y ) ) };
}

//! @brief World pixel centre of a grid cell.
[[nodiscard]] inline sf::Vector2f cell_centre_px( sf::Vector2i cell ) { return cell_to_px( cell ) + Constants::kGridSizePxF * 0.5f; }

} // namespace Game::Utils::Grid

#endif // SRC_UTILS_GRID_HPP__
