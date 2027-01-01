#ifndef SRC_COMPONENTS_PERSISTENT_EFFECTSVOLUME_HPP__
#define SRC_COMPONENTS_PERSISTENT_EFFECTSVOLUME_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Volume level for sound effects.
class EffectsVolume : public BasePersistentScalar<float>
{
public:
  //! @brief Construct with an initial volume value and optional min/max bounds.
  //! @param value initial effects volume
  //! @param min_value minimum allowed volume
  //! @param max_value maximum allowed volume
  EffectsVolume( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "EffectsVolume"
  [[nodiscard]] std::string class_name() const override { return "EffectsVolume"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_EFFECTSVOLUME_HPP__
