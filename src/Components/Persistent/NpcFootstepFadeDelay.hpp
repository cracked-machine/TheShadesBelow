#ifndef SRC_COMPONENTS_PERSISTENT_NPCFOOTSTEPFADEDELAY_HPP__
#define SRC_COMPONENTS_PERSISTENT_NPCFOOTSTEPFADEDELAY_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Persistent setting for the delay (in seconds) before an NPC footstep effect
//! (Cmp::Npc::NpcFootstep) begins fading out.
class NpcFootstepFadeDelay : public BasePersistentScalar<float>
{
public:
  //! @brief Construct a new NpcFootstepFadeDelay object.
  //! @param value Initial value.
  //! @param min_value Minimum allowed value.
  //! @param max_value Maximum allowed value.
  NpcFootstepFadeDelay( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Returns the class name used for identification and JSON serialization.
  //! @return std::string The class name.
  [[nodiscard]] std::string class_name() const override { return "NpcFootstepFadeDelay"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_NPCFOOTSTEPFADEDELAY_HPP__
