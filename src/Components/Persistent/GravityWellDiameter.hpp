#ifndef SRC_COMPONENTS_PERSISTENT_GRAVITYWELLDIAMETER_HPP__
#define SRC_COMPONENTS_PERSISTENT_GRAVITYWELLDIAMETER_HPP__

#include <Components/Persistent/BasePersistent.hpp>

namespace Game::Cmp::Persist
{

//! @brief Diameter (grid cells) of the wormhole's gravity well, centred on its singularity. 0 disables the pull.
//! See Sys::WormholeSystem::find_gravity_well_containing().
struct GravityWellDiameter : public BasePersistent<float>
{
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  GravityWellDiameter( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistent<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "GravityWellDiameter"
  [[nodiscard]] std::string class_name() const override { return "GravityWellDiameter"; }
  //! @brief Get the human-readable detail/description text (unset; see persist.json).
  //! @return std::string empty detail string
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_GRAVITYWELLDIAMETER_HPP__
