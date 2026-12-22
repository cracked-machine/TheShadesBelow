#ifndef SRC_UTILS_GRID_HPP__
#define SRC_UTILS_GRID_HPP__

#include <Utils/Constants.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <ranges>
#include <vector>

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

//! @brief The smallest rect, in grid cells, holding every cell of `cells`; an empty rect if there are none.
[[nodiscard]] inline sf::IntRect bounding_box( const std::vector<sf::Vector2i> &cells )
{
  if ( cells.empty() ) return {};
  sf::Vector2i lo = cells.front();
  sf::Vector2i hi = cells.front();
  for ( const auto &cell : cells )
  {
    lo = { std::min( lo.x, cell.x ), std::min( lo.y, cell.y ) };
    hi = { std::max( hi.x, cell.x ), std::max( hi.y, cell.y ) };
  }
  return { lo, hi - lo + sf::Vector2i{ 1, 1 } };
}

//! @brief Every cell of a rect in grid cells, in row-major order (y outer, x inner).
//! @param rect The rect in grid cells; a negative dimension counts as zero.
//! @return A lazy view of sf::Vector2i, one per cell, y outer and x inner.
[[nodiscard]] inline auto cells( const sf::IntRect &rect )
{
  return cells( rect.size ) | std::views::transform( [origin = rect.position]( sf::Vector2i cell ) { return origin + cell; } );
}

} // namespace Game::Utils::Grid

#endif // SRC_UTILS_GRID_HPP__
