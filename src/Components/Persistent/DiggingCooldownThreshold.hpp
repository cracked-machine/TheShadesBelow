#ifndef SRC_COMPONENTS_PERSISTENT_DIGGINGCOOLDOWNTHRESHOLD_HPP__
#define SRC_COMPONENTS_PERSISTENT_DIGGINGCOOLDOWNTHRESHOLD_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Minimum time, in seconds, the player must wait between successive digging actions.
struct DiggingCooldownThreshold : public BasePersistentScalar<float>
{
  //! @brief Construct with an initial cooldown value and optional min/max bounds.
  //! @param value initial cooldown value, in seconds
  //! @param min_value minimum allowed cooldown value
  //! @param max_value maximum allowed cooldown value
  DiggingCooldownThreshold( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "DiggingCooldownThreshold"
  [[nodiscard]] std::string class_name() const override { return "DiggingCooldownThreshold"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_DIGGINGCOOLDOWNTHRESHOLD_HPP__
