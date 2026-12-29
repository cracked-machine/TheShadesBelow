#ifndef SRC_UTILS_GRID_HPP__
#define SRC_UTILS_GRID_HPP__

#include <Utils/Cardinal.hpp>
#include <Utils/Constants.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <vector>

//! @brief Conversions between grid cells and world pixels (one cell is Constants::kGridSizePxF).
namespace Game::Utils::Grid
{

//! @brief Convert a grid position or grid size to pixels.
//! @param cell A grid cell (giving its top-left world pixel position) or a size in grid cells.
[[nodiscard]] sf::Vector2f cell_to_px( sf::Vector2i cell );

//! @brief Convert a rect in grid cells to world pixels.
[[nodiscard]] sf::FloatRect cell_to_px( const sf::IntRect &cells );

//! @brief The grid cell containing a world pixel position.
[[nodiscard]] sf::Vector2i px_to_cell( sf::Vector2f px );

//! @brief The grid cells a world pixel rect overlaps. Cells it only touches at an edge are left out.
[[nodiscard]] sf::IntRect px_to_cells( const sf::FloatRect &px );

//! @brief World pixel centre of a grid cell.
[[nodiscard]] sf::Vector2f cell_centre_px( sf::Vector2i cell );

//! @brief Every cell of a grid of the given size, in row-major order (y outer, x inner).
//! @param size The grid size in cells; a negative dimension counts as zero.
[[nodiscard]] std::vector<sf::Vector2i> cells( sf::Vector2i size );

//! @copydoc cells( sf::Vector2i )
[[nodiscard]] std::vector<sf::Vector2i> cells( sf::Vector2u size );

//! @brief Every cell of a rect in grid cells, in row-major order (y outer, x inner).
//! @param rect The rect in grid cells; a negative dimension counts as zero.
[[nodiscard]] std::vector<sf::Vector2i> cells( const sf::IntRect &rect );

//! @brief Whether a cell lies inside a grid of the given size.
[[nodiscard]] bool in_bounds( sf::Vector2i cell, sf::Vector2i size );

//! @brief Whether a rect lies wholly inside a grid of the given size (tested by its first and last cells).
[[nodiscard]] bool in_bounds( const sf::IntRect &rect, sf::Vector2i size );

//! @brief The `length` cells deep strip running alongside `rect`, on its `dir` side.
//! @param dir A cardinal step: only its sign on one axis is used.
[[nodiscard]] sf::IntRect beyond_rect( const sf::IntRect &rect, sf::Vector2i dir, int length );

//! @brief A rect grown by `by` cells on every side (shrunk if `by` is negative).
[[nodiscard]] sf::IntRect expanded( const sf::IntRect &rect, int by );

//! @brief The `size` x `size` square outside `rect` on its `dir` side, centred across that side, with its far edge
//!        `reach` cells out from `rect`.
//! @param reach Distance from `rect` to the square's far edge; keep it at least `size` so the square lies wholly
//!        outside `rect`.
[[nodiscard]] sf::IntRect centred_square_outside_of( const sf::IntRect &rect, sf::Vector2i dir, int reach, int size );

//! @brief Row-major index of an in-bounds cell in a grid `width` cells wide.
[[nodiscard]] std::size_t cell_index( sf::Vector2i cell, int width );

//! @brief The smallest rect, in grid cells, holding every cell of `cells`; an empty rect if there are none.
[[nodiscard]] sf::IntRect bounding_box( const std::vector<sf::Vector2i> &cells );

//! @brief 4-connected flood fill from `seed` over the in-bounds cells `accept` lets through, marking them in `visited`.
//! @param size Map size in grid cells; `visited` is row-major over it.
//! @return The cells reached, `seed` included.
template <typename Accept>
std::vector<sf::Vector2i> flood_fill( sf::Vector2i seed, sf::Vector2i size, std::vector<bool> &visited, Accept accept )
{
  auto index = [&]( sf::Vector2i cell ) { return cell_index( cell, size.x ); };
  std::vector<sf::Vector2i> component;
  std::vector<sf::Vector2i> stack{ seed };
  visited.at( index( seed ) ) = true;
  while ( not stack.empty() )
  {
    const sf::Vector2i cell = stack.back();
    stack.pop_back();
    component.push_back( cell );
    for ( const Utils::Cardinal dir : Utils::Cardinal() )
    {
      const sf::Vector2i next = cell + dir.step();
      if ( not in_bounds( next, size ) or visited.at( index( next ) ) or not accept( next ) ) continue;
      visited.at( index( next ) ) = true;
      stack.push_back( next );
    }
  }
  return component;
}

} // namespace Game::Utils::Grid

#endif // SRC_UTILS_GRID_HPP__
