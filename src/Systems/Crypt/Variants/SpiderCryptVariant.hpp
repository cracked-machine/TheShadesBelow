#ifndef SRC_SYSTEMS_CRYPT_VARIANTS_SPIDERCRYPTVARIANT_HPP__
#define SRC_SYSTEMS_CRYPT_VARIANTS_SPIDERCRYPTVARIANT_HPP__

#include <Systems/Crypt/Variants/FixedCryptVariant.hpp>

namespace Game::Sys::Crypt
{

//! @brief A fixed, densely connected crypt with no lava, levers or spike traps, under the normal night lighting: every
//! open room is infested with Cmp::Persist::CryptMaxSpiders wandering spiders ("npc.cryptspider"). Each floor cell a
//! spider rests on gets a cobweb, which slows the player; spider bites hurt and envenom as usual.
class SpiderCryptVariant : public FixedCryptVariant
{
public:
  using FixedCryptVariant::FixedCryptVariant;

  [[nodiscard]] std::string_view name() const override { return "Spiders"; }

  //! @brief As FixedCryptVariant, without spike traps in the passages
  [[nodiscard]] PassageConfig passage_config() const override;

  //! @brief Spin cobwebs under resting spiders and slow the player on them
  //! @param dt Time elapsed since the last frame
  void update( sf::Time dt ) override;

protected:
  //! @brief Spawn the spiders, once the navmesh is settled
  void on_passages_connected() override;
};

} // namespace Game::Sys::Crypt

#endif // SRC_SYSTEMS_CRYPT_VARIANTS_SPIDERCRYPTVARIANT_HPP__
