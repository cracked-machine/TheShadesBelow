#ifndef SRC_COMPONENTS_PERSISTENT_NPCWATCHMANSPAWNCOOLDOWN_HPP__
#define SRC_COMPONENTS_PERSISTENT_NPCWATCHMANSPAWNCOOLDOWN_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Minimum time between consecutive Watchman NPC spawns.
class NpcWatchmanSpawnCooldown : public BasePersistentScalar<float>
{
public:
  //! @brief Construct the Watchman spawn cooldown setting.
  //! @param value Initial cooldown duration, in seconds.
  //! @param min_value Minimum allowed value (ImGui slider bound).
  //! @param max_value Maximum allowed value (ImGui slider bound).
  NpcWatchmanSpawnCooldown( float value = 0, float min_value = 0, float max_value = 0 )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "NpcWatchmanSpawnCooldown"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_NPCWATCHMANSPAWNCOOLDOWN_HPP__
