#ifndef SRC_COMPONENTS_PERSISTENT_NPCWATCHMANGUNFIRERATE_HPP__
#define SRC_COMPONENTS_PERSISTENT_NPCWATCHMANGUNFIRERATE_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Rate at which the Watchman NPC's gun fires (cock-to-fire delay).
class NpcWatchmanGunFireRate : public BasePersistentScalar<float>
{
public:
  //! @brief Construct the Watchman gun fire rate setting.
  //! @param value Initial fire rate.
  //! @param min_value Minimum allowed value (ImGui slider bound).
  //! @param max_value Maximum allowed value (ImGui slider bound).
  NpcWatchmanGunFireRate( float value = 0, float min_value = 0, float max_value = 0 )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "NpcWatchmanGunFireRate"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_NPCWATCHMANGUNFIRERATE_HPP__
