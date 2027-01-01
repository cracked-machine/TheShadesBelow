#ifndef SRC_COMPONENTS_PERSISTENT_CRYPTDARKTORCHRADIUSSCALE_HPP__
#define SRC_COMPONENTS_PERSISTENT_CRYPTDARKTORCHRADIUSSCALE_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Multiplier on the player's torch radius (Cmp::TorchRadius) in crypts whose lights are out (Cmp::Crypt::DarkTorch).
//! Widens both the drawn light and the area NPCs treat as lit.
struct CryptDarkTorchRadiusScale : public BasePersistentScalar<float>
{
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  CryptDarkTorchRadiusScale( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "CryptDarkTorchRadiusScale"
  [[nodiscard]] std::string class_name() const override { return "CryptDarkTorchRadiusScale"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_CRYPTDARKTORCHRADIUSSCALE_HPP__
