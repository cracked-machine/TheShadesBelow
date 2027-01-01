#ifndef SRC_COMPONENTS_PERSISTENT_COBWEBSLOWFACTOR_HPP__
#define SRC_COMPONENTS_PERSISTENT_COBWEBSLOWFACTOR_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Multiplier applied to the player's movement speed while they stand on an intact cobweb (crypt and ruin).
class CobwebSlowFactor : public BasePersistentScalar<float>
{
public:
  //! @brief Construct a new CobwebSlowFactor object.
  //! @param value Initial modifier value.
  //! @param min_value Minimum allowed modifier value.
  //! @param max_value Maximum allowed modifier value.
  CobwebSlowFactor( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Returns the class name used for identification and JSON serialization.
  //! @return std::string The class name.
  [[nodiscard]] std::string class_name() const override { return "CobwebSlowFactor"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_COBWEBSLOWFACTOR_HPP__
