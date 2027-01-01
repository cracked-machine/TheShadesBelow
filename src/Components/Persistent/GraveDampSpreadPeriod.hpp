#ifndef SRC_COMPONENTS_PERSISTENT_GRAVEDAMPSPREADPERIOD_HPP__
#define SRC_COMPONENTS_PERSISTENT_GRAVEDAMPSPREADPERIOD_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Seconds between GraveDamp spread ticks. See Sys::FumeSystem.
struct GraveDampSpreadPeriod : public BasePersistentScalar<float>
{
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  GraveDampSpreadPeriod( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "GraveDampSpreadPeriod"
  [[nodiscard]] std::string class_name() const override { return "GraveDampSpreadPeriod"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_GRAVEDAMPSPREADPERIOD_HPP__
