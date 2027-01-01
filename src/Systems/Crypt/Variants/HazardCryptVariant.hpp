#ifndef SRC_SYSTEMS_CRYPT_VARIANTS_HAZARDCRYPTVARIANT_HPP__
#define SRC_SYSTEMS_CRYPT_VARIANTS_HAZARDCRYPTVARIANT_HPP__

#include <Systems/Crypt/Variants/FixedCryptVariant.hpp>

namespace Game::Sys::Crypt
{

//! @brief A fixed, densely connected crypt with no lava or levers: a sinkhole field and a corruption field open at the
//! map centre and spread, competing for the floor. Sinkholes slowly swallow passages and rooms, cutting off some routes;
//! corruption spreads quickly, draining the health of anything that crosses it.
class HazardCryptVariant : public FixedCryptVariant
{
public:
  using FixedCryptVariant::FixedCryptVariant;

  [[nodiscard]] std::string_view name() const override { return "Hazards"; }

  //! @brief Seeded and spread by CryptScene
  [[nodiscard]] SpreadingHazards spreading_hazards() const override
  {
    return {
        .sinkholes = true,
        .corruption = true,
    };
  }
};

} // namespace Game::Sys::Crypt

#endif // SRC_SYSTEMS_CRYPT_VARIANTS_HAZARDCRYPTVARIANT_HPP__
