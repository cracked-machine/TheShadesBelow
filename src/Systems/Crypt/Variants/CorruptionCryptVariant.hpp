#ifndef SRC_SYSTEMS_CRYPT_VARIANTS_CORRUPTIONCRYPTVARIANT_HPP__
#define SRC_SYSTEMS_CRYPT_VARIANTS_CORRUPTIONCRYPTVARIANT_HPP__

#include <Systems/Crypt/Variants/FixedCryptVariant.hpp>

namespace Game::Sys::Crypt
{

//! @brief A fixed, densely connected crypt with no lava or levers, in total darkness lit only by torches: a corruption field seeps out from the map centre and spreads quickly, draining the health of anything that crosses it.
class CorruptionCryptVariant : public FixedCryptVariant
{
public:
  using FixedCryptVariant::FixedCryptVariant;

  [[nodiscard]] std::string_view name() const override { return "Corruption"; }

  //! @brief Seeded and spread by CryptScene
  [[nodiscard]] SpreadingHazard spreading_hazard() const override { return SpreadingHazard::CORRUPTION; }

protected:
  //! @brief The lights are out for the whole crypt
  void on_rooms_opened() override { lights_out(); }
};

} // namespace Game::Sys::Crypt

#endif // SRC_SYSTEMS_CRYPT_VARIANTS_CORRUPTIONCRYPTVARIANT_HPP__
