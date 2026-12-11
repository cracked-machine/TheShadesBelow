#ifndef SRC_COMPONENTS_PERSISTENT_CRYPTDARKTORCHRADIUSSCALE_HPP__
#define SRC_COMPONENTS_PERSISTENT_CRYPTDARKTORCHRADIUSSCALE_HPP__

#include <Components/Persistent/BasePersistent.hpp>

namespace Game::Cmp::Persist
{

//! @brief Multiplier on the player's torch radius (Cmp::TorchRadius) in crypts whose lights are out (Cmp::Crypt::DarkTorch).
//! Widens both the drawn light and the area NPCs treat as lit.
struct CryptDarkTorchRadiusScale : public BasePersistent<float>
{
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  CryptDarkTorchRadiusScale( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistent<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "CryptDarkTorchRadiusScale"
  [[nodiscard]] std::string class_name() const override { return "CryptDarkTorchRadiusScale"; }
  //! @brief Get the human-readable detail/description text (currently unset).
  //! @return std::string empty detail string
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_CRYPTDARKTORCHRADIUSSCALE_HPP__
