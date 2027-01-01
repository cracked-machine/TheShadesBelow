#ifndef SRC_COMPONENTS_PERSISTENT_FULLCHARGEDURATION_HPP__
#define SRC_COMPONENTS_PERSISTENT_FULLCHARGEDURATION_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Seconds a bow draw or item throw must be charged to reach the mouse position.
struct FullChargeDuration : public BasePersistentScalar<float>
{
  //! @brief Construct with an initial duration, in seconds and optional min/max bounds.
  //! @param value initial duration, in seconds
  //! @param min_value minimum allowed duration, in seconds
  //! @param max_value maximum allowed duration, in seconds
  FullChargeDuration( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "FullChargeDuration"
  [[nodiscard]] std::string class_name() const override { return "FullChargeDuration"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_FULLCHARGEDURATION_HPP__
