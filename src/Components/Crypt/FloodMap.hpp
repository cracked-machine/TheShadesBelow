#ifndef SRC_COMPONENTS_CRYPT_FLOODMAP_HPP__
#define SRC_COMPONENTS_CRYPT_FLOODMAP_HPP__

#include <Utils/Grid.hpp>

#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Game::Cmp::Crypt
{

//! @brief Water depth of one grid cell in a flooded crypt.
enum class FloodDepth : std::uint8_t {
  //! Dry, or outside the map
  NONE = 0,
  //! Shallow water: no slowdown
  LOW = 1,
  //! Deep water: slows the player and NPCs by Cmp::Persist::CryptFloodDeepSlowFactor
  HIGH = 2
};

//! @brief Singleton on a crypt-scene entity: the water depth of every grid cell of a flooded crypt (see
//! Sys::Crypt::FloodedCryptVariant). Drawn by Sprites::CryptFloodShader, sinks sprites in RenderGameSystem and slows
//! movement through Utils::get_flood_speed_multiplier(). Lives in the crypt registry only and is never transferred back
//! to the graveyard (see RegistryTransfer::copy_reg()).
struct FloodMap
{
  //! @brief Map size in grid cells
  sf::Vector2u size_cells{};
  //! @brief Row-major FloodDepth per cell, size_cells.x * size_cells.y entries
  std::vector<FloodDepth> depth;

  //! @brief Depth of a grid cell
  //! @param cell Grid cell
  //! @return The cell's depth, FloodDepth::NONE outside the map
  [[nodiscard]] FloodDepth depth_at( sf::Vector2i cell ) const
  {
    if ( cell.x < 0 or cell.y < 0 or cell.x >= static_cast<int>( size_cells.x ) or cell.y >= static_cast<int>( size_cells.y ) )
    {
      return FloodDepth::NONE;
    }
    const auto idx = ( static_cast<std::size_t>( cell.y ) * size_cells.x ) + static_cast<std::size_t>( cell.x );
    return idx < depth.size() ? depth[idx] : FloodDepth::NONE;
  }

  //! @brief Depth at a world position
  //! @param px World position, in pixels
  //! @return The depth of the cell containing px
  [[nodiscard]] FloodDepth depth_at_px( sf::Vector2f px ) const { return depth_at( Utils::Grid::px_to_cell( px ) ); }
};

} // namespace Game::Cmp::Crypt

#endif // SRC_COMPONENTS_CRYPT_FLOODMAP_HPP__
