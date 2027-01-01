#ifndef SRC_COMPONENTS_PERSISTENT_GRAVITYWELLFORCE_HPP__
#define SRC_COMPONENTS_PERSISTENT_GRAVITYWELLFORCE_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Speed (px/s) at which the wormhole's gravity well pulls the player and NPCs towards its singularity. 0 disables the pull.
struct GravityWellForce : public BasePersistentScalar<float>
{
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  GravityWellForce( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "GravityWellForce"
  [[nodiscard]] std::string class_name() const override { return "GravityWellForce"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_GRAVITYWELLFORCE_HPP__
