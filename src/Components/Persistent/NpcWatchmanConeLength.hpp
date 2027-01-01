#ifndef SRC_COMPONENTS_PERSISTENT_NPCWATCHMANCONELENGTH_HPP__
#define SRC_COMPONENTS_PERSISTENT_NPCWATCHMANCONELENGTH_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Reach (length) of the Watchman NPC's torch/vision detection cone.
class NpcWatchmanConeLength : public BasePersistentScalar<float>
{
public:
  //! @brief Construct the Watchman cone length setting.
  //! @param value Initial cone reach.
  //! @param min_value Minimum allowed value (ImGui slider bound).
  //! @param max_value Maximum allowed value (ImGui slider bound).
  NpcWatchmanConeLength( float value = 0, float min_value = 0, float max_value = 0 )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "NpcWatchmanConeLength"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_NPCWATCHMANCONELENGTH_HPP__
