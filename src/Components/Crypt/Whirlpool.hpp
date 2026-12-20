#ifndef SRC_COMPONENTS_CRYPT_WHIRLPOOL_HPP__
#define SRC_COMPONENTS_CRYPT_WHIRLPOOL_HPP__

namespace Game::Cmp::Crypt
{

//! @brief A whirlpool in the Flooded crypt's water, on an entity whose Cmp::Position is its footprint (top-left,
//! size_px square). Placed by Sys::CryptSystem::add_whirlpools(), drawn entirely by Sprites::CryptFloodShader, and
//! pulls the player and NPCs towards its centre like a wormhole's gravity well (see Sys::WhirlpoolSystem, Sys::AttractorSystem).
//! Walkable floor: it adds no obstacle. Lives in the crypt registry only and is never transferred back to the
//! graveyard (see RegistryTransfer::copy_reg()).
struct Whirlpool
{
  //! @brief Width and height of the footprint, in pixels: one grid cell (16) or two (32)
  float size_px{ 16.f };
};

} // namespace Game::Cmp::Crypt

#endif // SRC_COMPONENTS_CRYPT_WHIRLPOOL_HPP__
