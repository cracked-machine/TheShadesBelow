#ifndef SRC_COMPONENTS_PERSISTENT_NPCCROWPERCHSPEED_HPP__
#define SRC_COMPONENTS_PERSISTENT_NPCCROWPERCHSPEED_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Speed a perched crow walks along its grave, in world px/s.
struct NpcCrowPerchSpeed : public BasePersistentScalar<float>
{
  //! @brief Construct with an initial speed and optional min/max bounds.
  //! @param value initial speed, in world px/s
  //! @param min_value minimum allowed speed
  //! @param max_value maximum allowed speed
  NpcCrowPerchSpeed( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "NpcCrowPerchSpeed"
  [[nodiscard]] std::string class_name() const override { return "NpcCrowPerchSpeed"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_NPCCROWPERCHSPEED_HPP__
