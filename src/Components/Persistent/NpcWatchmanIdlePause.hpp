#ifndef SRC_COMPONENTS_PERSISTENT_NPCWATCHMANIDLEPAUSE_HPP__
#define SRC_COMPONENTS_PERSISTENT_NPCWATCHMANIDLEPAUSE_HPP__

#include <Components/Persistent/BasePersistent.hpp>

namespace Game::Cmp::Persist
{

//! @brief How long (seconds) an idle Watchman NPC pauses after turning before it walks, and again after the walk before it
//! turns.
class NpcWatchmanIdlePause : public BasePersistent<float>
{
public:
  //! @brief Construct the Watchman idle pause setting.
  //! @param value Initial duration.
  //! @param min_value Minimum allowed value (ImGui slider bound).
  //! @param max_value Maximum allowed value (ImGui slider bound).
  NpcWatchmanIdlePause( float value = 0, float min_value = 0, float max_value = 0 )
      : BasePersistent<float>( value, min_value, max_value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "NpcWatchmanIdlePause"; }
  //! @brief Returns the display description for this setting.
  [[nodiscard]] const std::string get_detail() const override { return detail; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_NPCWATCHMANIDLEPAUSE_HPP__
