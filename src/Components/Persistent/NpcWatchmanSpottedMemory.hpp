#ifndef SRC_COMPONENTS_PERSISTENT_NPCWATCHMANSPOTTEDMEMORY_HPP__
#define SRC_COMPONENTS_PERSISTENT_NPCWATCHMANSPOTTEDMEMORY_HPP__

#include <Components/Persistent/BasePersistent.hpp>

namespace Game::Cmp::Persist
{

//! @brief How long (seconds) a Watchman NPC keeps facing the direction it last spotted the player in, after losing
//! them, before going back to its idle direction changes.
class NpcWatchmanSpottedMemory : public BasePersistent<float>
{
public:
  //! @brief Construct the Watchman spotted-direction memory setting.
  //! @param value Initial duration.
  //! @param min_value Minimum allowed value (ImGui slider bound).
  //! @param max_value Maximum allowed value (ImGui slider bound).
  NpcWatchmanSpottedMemory( float value = 0, float min_value = 0, float max_value = 0 )
      : BasePersistent<float>( value, min_value, max_value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "NpcWatchmanSpottedMemory"; }
  //! @brief Returns the display description for this setting.
  [[nodiscard]] const std::string get_detail() const override { return detail; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_NPCWATCHMANSPOTTEDMEMORY_HPP__
