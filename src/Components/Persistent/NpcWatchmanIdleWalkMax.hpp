#ifndef SRC_COMPONENTS_PERSISTENT_NPCWATCHMANIDLEWALKMAX_HPP__
#define SRC_COMPONENTS_PERSISTENT_NPCWATCHMANIDLEWALKMAX_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Most grid cells an idle Watchman NPC walks after each turn; the distance is random. 0 disables walking.
class NpcWatchmanIdleWalkMax : public BasePersistentScalar<uint8_t>
{
public:
  //! @brief Construct the Watchman idle walk maximum setting.
  //! @param value Initial maximum count.
  //! @param min_value Minimum allowed value (ImGui slider bound).
  //! @param max_value Maximum allowed value (ImGui slider bound).
  NpcWatchmanIdleWalkMax( uint8_t value = 0, uint8_t min_value = 0, uint8_t max_value = 0 )
      : BasePersistentScalar<uint8_t>( value, min_value, max_value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "NpcWatchmanIdleWalkMax"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_NPCWATCHMANIDLEWALKMAX_HPP__
