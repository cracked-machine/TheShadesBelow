#ifndef SRC_COMPONENTS_PERSISTENT_NPCCONTAINERSPAWNDISTANCE_HPP__
#define SRC_COMPONENTS_PERSISTENT_NPCCONTAINERSPAWNDISTANCE_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Scale multiplier applied to an NPC container's bounds when testing whether the player is
//!        close enough to activate (spawn) the NPC inside it.
class NpcContainerSpawnDistance : public BasePersistentScalar<float>
{
public:
  //! @brief Construct the NPC container spawn distance setting.
  //! @param value Initial scale multiplier.
  //! @param min_value Minimum allowed value (ImGui slider bound).
  //! @param max_value Maximum allowed value (ImGui slider bound).
  NpcContainerSpawnDistance( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "NpcContainerSpawnDistance"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_NPCCONTAINERSPAWNDISTANCE_HPP__
