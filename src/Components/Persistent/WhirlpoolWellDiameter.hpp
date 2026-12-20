#ifndef SRC_COMPONENTS_PERSISTENT_WHIRLPOOLWELLDIAMETER_HPP__
#define SRC_COMPONENTS_PERSISTENT_WHIRLPOOLWELLDIAMETER_HPP__

#include <Components/Persistent/BasePersistent.hpp>

namespace Game::Cmp::Persist
{

//! @brief Diameter (grid cells) of a 16px whirlpool's pull, centred on the whirlpool; doubled for a 32px one.
//! 0 disables the pull. The Flooded crypt's counterpart of GravityWellDiameter, see Sys::find_attractor_well_containing().
struct WhirlpoolWellDiameter : public BasePersistent<float>
{
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  WhirlpoolWellDiameter( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistent<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "WhirlpoolWellDiameter"
  [[nodiscard]] std::string class_name() const override { return "WhirlpoolWellDiameter"; }
  //! @brief Get the human-readable detail/description text (unset; see persist.json).
  //! @return std::string empty detail string
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_WHIRLPOOLWELLDIAMETER_HPP__
