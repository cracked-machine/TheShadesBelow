#include <Utils/Grid.hpp>

#include <algorithm>
#include <cmath>

namespace Game::Utils::Grid
{

[[nodiscard]] sf::Vector2f cell_to_px( sf::Vector2i cell )
{
  return { static_cast<float>( cell.x ) * Constants::kGridSizePxF.x, static_cast<float>( cell.y ) * Constants::kGridSizePxF.y };
}

[[nodiscard]] sf::FloatRect cell_to_px( const sf::IntRect &cells )
{
  return { cell_to_px( cells.position ), cell_to_px( cells.size ) };
}

[[nodiscard]] sf::Vector2i px_to_cell( sf::Vector2f px )
{
  return { static_cast<int>( std::floor( px.x / Constants::kGridSizePxF.x ) ), static_cast<int>( std::floor( px.y / Constants::kGridSizePxF.y ) ) };
}

[[nodiscard]] sf::IntRect px_to_cells( const sf::FloatRect &px )
{
  const sf::Vector2i first = px_to_cell( px.position );
  const sf::Vector2f end_px = px.position + px.size;
  const sf::Vector2i end{
      static_cast<int>( std::ceil( end_px.x / Constants::kGridSizePxF.x ) ),
      static_cast<int>( std::ceil( end_px.y / Constants::kGridSizePxF.y ) )
  };
  return { first, end - first };
}

[[nodiscard]] sf::Vector2f cell_centre_px( sf::Vector2i cell )
{
  return cell_to_px( cell ) + Constants::kGridSizePxF * 0.5f;
}

[[nodiscard]] std::vector<sf::Vector2i> cells( sf::Vector2i size )
{
  std::vector<sf::Vector2i> result;
  if ( size.x <= 0 || size.y <= 0 ) return result;
  result.reserve( static_cast<std::size_t>( size.x ) * static_cast<std::size_t>( size.y ) );
  for ( int y = 0; y < size.y; ++y )
    for ( int x = 0; x < size.x; ++x )
      result.emplace_back( x, y );
  return result;
}

[[nodiscard]] std::vector<sf::Vector2i> cells( sf::Vector2u size )
{
  return cells( sf::Vector2i( size ) );
}

[[nodiscard]] std::vector<sf::Vector2i> cells( const sf::IntRect &rect )
{
  auto result = cells( rect.size );
  for ( auto &cell : result )
    cell += rect.position;
  return result;
}

[[nodiscard]] bool in_bounds( sf::Vector2i cell, sf::Vector2i size )
{
  return cell.x >= 0 and cell.y >= 0 and cell.x < size.x and cell.y < size.y;
}

[[nodiscard]] bool in_bounds( const sf::IntRect &rect, sf::Vector2i size )
{
  return in_bounds( rect.position, size ) and in_bounds( rect.position + rect.size - sf::Vector2i{ 1, 1 }, size );
}

[[nodiscard]] sf::IntRect beyond_rect( const sf::IntRect &rect, sf::Vector2i dir, int length )
{
  if ( dir.x < 0 ) return { { rect.position.x - length, rect.position.y }, { length, rect.size.y } };
  if ( dir.x > 0 ) return { { rect.position.x + rect.size.x, rect.position.y }, { length, rect.size.y } };
  if ( dir.y < 0 ) return { { rect.position.x, rect.position.y - length }, { rect.size.x, length } };
  return { { rect.position.x, rect.position.y + rect.size.y }, { rect.size.x, length } };
}

[[nodiscard]] sf::IntRect expanded( const sf::IntRect &rect, int by )
{
  return { rect.position - sf::Vector2i{ by, by }, rect.size + sf::Vector2i{ 2 * by, 2 * by } };
}

[[nodiscard]] sf::FloatRect expanded_px( const sf::FloatRect &px, int by ) { return cell_to_px( expanded( px_to_cells( px ), by ) ); }

[[nodiscard]] sf::IntRect centred_square_outside_of( const sf::IntRect &rect, sf::Vector2i dir, int reach, int size )
{
  if ( dir.y != 0 )
  {
    const int x = rect.position.x + ( ( rect.size.x - size ) / 2 );
    const int y = dir.y < 0 ? rect.position.y - reach : rect.position.y + rect.size.y + reach - size;
    return { { x, y }, { size, size } };
  }
  const int x = dir.x < 0 ? rect.position.x - reach : rect.position.x + rect.size.x + reach - size;
  const int y = rect.position.y + ( ( rect.size.y - size ) / 2 );
  return { { x, y }, { size, size } };
}

[[nodiscard]] std::size_t cell_index( sf::Vector2i cell, int width )
{
  return ( cell.y * width ) + cell.x;
}

//! @brief The smallest rect, in grid cells, holding every cell of `cells`; an empty rect if there are none.
[[nodiscard]] sf::IntRect bounding_box( const std::vector<sf::Vector2i> &cells )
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

} // namespace Game::Utils::Grid