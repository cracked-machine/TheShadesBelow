#ifndef SRC_SYSTEMS_CRYPT_VARIANTS_SINKHOLECRYPTVARIANT_HPP__
#define SRC_SYSTEMS_CRYPT_VARIANTS_SINKHOLECRYPTVARIANT_HPP__

#include <Systems/Crypt/Variants/FixedCryptVariant.hpp>

namespace Game::Sys::Crypt
{

//! @brief A fixed, densely connected crypt with no lava or levers, in total darkness lit only by torches: a sinkhole field opens at the map centre and slowly swallows passages and rooms, cutting off some routes.
class SinkholeCryptVariant : public FixedCryptVariant
{
public:
  using FixedCryptVariant::FixedCryptVariant;

  [[nodiscard]] std::string_view name() const override { return "Sinkholes"; }

  //! @brief Seeded and spread by CryptScene
  [[nodiscard]] SpreadingHazard spreading_hazard() const override { return SpreadingHazard::SINKHOLE; }

protected:
  //! @brief The lights are out for the whole crypt
  void on_rooms_opened() override { lights_out(); }
};

} // namespace Game::Sys::Crypt

#endif // SRC_SYSTEMS_CRYPT_VARIANTS_SINKHOLECRYPTVARIANT_HPP__
