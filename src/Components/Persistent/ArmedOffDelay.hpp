#ifndef SRC_COMPONENTS_PERSISTENT_ARMEDOFFDELAY_HPP__
#define SRC_COMPONENTS_PERSISTENT_ARMEDOFFDELAY_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Delay between each concentric obstacle in a bomb pattern being disarmed (exploding).
class ArmedOffDelay : public BasePersistentScalar<float>
{
public:
  //! @brief Construct with an initial delay and optional min/max bounds.
  //! @param delay initial delay
  //! @param min_value minimum allowed delay
  //! @param max_value maximum allowed delay
  ArmedOffDelay( float delay = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( delay, min_value, max_value )
  {
  }

  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "ArmedOffDelay"
  [[nodiscard]] std::string class_name() const override { return "ArmedOffDelay"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_ARMEDOFFDELAY_HPP__
