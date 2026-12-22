#ifndef SRC_UTILS_GRID_HPP__
#define SRC_UTILS_GRID_HPP__

#include <Utils/Constants.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <ranges>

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
[[nodiscard]] inline sf::FloatRect cell_to_px( const sf::IntRect &cells )
{
  return { cell_to_px( cells.position ), cell_to_px( cells.size ) };
}

//! @brief The grid cell containing a world pixel position.
[[nodiscard]] inline sf::Vector2i px_to_cell( sf::Vector2f px )
{
  return { static_cast<int>( std::floor( px.x / Constants::kGridSizePxF.x ) ), static_cast<int>( std::floor( px.y / Constants::kGridSizePxF.y ) ) };
}

//! @brief World pixel centre of a grid cell.
[[nodiscard]] inline sf::Vector2f cell_centre_px( sf::Vector2i cell )
{
  return cell_to_px( cell ) + Constants::kGridSizePxF * 0.5f;
}

//! @brief Every cell of a grid of the given size, in row-major order (y outer, x inner).
//! @param size The grid size in cells; a negative dimension counts as zero.
//! @return A lazy, random-access view of sf::Vector2i, one per cell, y outer and x inner.
[[nodiscard]] inline auto cells( sf::Vector2i size )
{
  auto rows = std::views::iota( 0, std::max( 0, size.y ) );
  auto cols = std::views::iota( 0, std::max( 0, size.x ) );
  return std::views::cartesian_product( rows, cols ) | std::views::transform( []( std::tuple<int, int> yx )
  {
    auto [y, x] = yx;
    return sf::Vector2i{ x, y };
  } );
}

//! @brief Row-major index of an in-bounds cell in a grid `width` cells wide.
[[nodiscard]] inline std::size_t cell_index( sf::Vector2i cell, int width )
{
  return static_cast<std::size_t>( ( cell.y * width ) + cell.x );
}

//! @copydoc cells( sf::Vector2i )
[[nodiscard]] inline auto cells( sf::Vector2u size )
{
  return cells( sf::Vector2i( size ) );
}

} // namespace Game::Utils::Grid

#endif // SRC_UTILS_GRID_HPP__
