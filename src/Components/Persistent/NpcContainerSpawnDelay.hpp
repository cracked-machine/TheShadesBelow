#ifndef SRC_COMPONENTS_PERSISTENT_NPCCONTAINERSPAWNDELAY_HPP__
#define SRC_COMPONENTS_PERSISTENT_NPCCONTAINERSPAWNDELAY_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Delay in seconds between the player coming within spawn distance of an NPC container
//!        and the NPC inside it being spawned.
class NpcContainerSpawnDelay : public BasePersistentScalar<float>
{
public:
  //! @brief Construct the NPC container spawn delay setting.
  //! @param value Initial delay in seconds.
  //! @param min_value Minimum allowed value (ImGui slider bound).
  //! @param max_value Maximum allowed value (ImGui slider bound).
  NpcContainerSpawnDelay( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "NpcContainerSpawnDelay"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_NPCCONTAINERSPAWNDELAY_HPP__
