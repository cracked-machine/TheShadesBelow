#ifndef SRC_SYSTEMS_CRYPT_VARIANTS_FLOODEDCRYPTVARIANT_HPP__
#define SRC_SYSTEMS_CRYPT_VARIANTS_FLOODEDCRYPTVARIANT_HPP__

#include <Systems/Crypt/Variants/FixedCryptVariant.hpp>

namespace Game::Sys::Crypt
{

//! @brief A fixed, densely connected crypt with no lava or levers, under the normal night lighting, with the whole
//! floor under water. A seeded noise field splits it into shallow water (Cmp::Crypt::FloodDepth::LOW, walked at normal
//! speed) and blobs of deep water (FloodDepth::HIGH), which slow the player and NPCs by
//! Cmp::Persist::CryptFloodDeepSlowFactor. The depths are kept in a Cmp::Crypt::FloodMap, drawn by
//! Sprites::CryptFloodShader; sprites standing in the water sink into it by its depth (see RenderGameSystem).
//! Every open room has kRottenWallsPerRoom rotten walls (Cmp::Crypt::RottenWall) on its border, which crumble as the
//! player comes near and release a slug, maggot or rat (see Sys::CryptSystem::crumble_nearby_rotten_walls()). They
//! are the crypt's only NPCs, apart from the exit wave. Up to Cmp::Persist::WhirlpoolMaxCount whirlpools
//! (Cmp::Crypt::Whirlpool, see Sys::CryptSystem::add_whirlpools()) swirl in the water, drawn by the flood shader, and
//! pull the player and NPCs towards their centres like a wormhole's gravity well.
class FloodedCryptVariant : public FixedCryptVariant
{
public:
  using FixedCryptVariant::FixedCryptVariant;

  [[nodiscard]] std::string_view name() const override { return "Flooded"; }

  //! @brief As CryptVariant::generate(), then flood the map (see Cmp::Crypt::FloodMap)
  //! @param map_size_grid Map size in grid cells
  void generate( sf::Vector2u map_size_grid ) override;

  //! @brief As FixedCryptVariant, then crumble any rotten wall the player is near
  //! @param dt Time elapsed since the last frame
  void update( sf::Time dt ) override;

protected:
  //! @brief Place the rotten walls and whirlpools, once the passages and navmesh are settled
  void on_passages_connected() override;

private:
  //! @brief Rotten walls placed on each open room's border
  static constexpr int kRottenWallsPerRoom{ 2 };
  //! @brief Noise value above which a cell is deep water: around a third of the map
  static constexpr float kHighWaterThreshold{ 0.58f };
  //! @brief Spacing in grid cells of the coarse noise lattice: roughly the size of a deep-water blob
  static constexpr int kCoarseSpacing{ 10 };
  //! @brief Spacing in grid cells of the fine noise lattice, which roughens the blobs' edges
  static constexpr int kFineSpacing{ 4 };
};

} // namespace Game::Sys::Crypt

#endif // SRC_SYSTEMS_CRYPT_VARIANTS_FLOODEDCRYPTVARIANT_HPP__
