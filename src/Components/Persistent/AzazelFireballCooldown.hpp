#ifndef SRC_COMPONENTS_PERSISTENT_AZAZELFIREBALLCOOLDOWN_HPP__
#define SRC_COMPONENTS_PERSISTENT_AZAZELFIREBALLCOOLDOWN_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Seconds between each fireball Azazel shoots at the player.
struct AzazelFireballCooldown : public BasePersistentScalar<float>
{
  //! @brief Construct with an initial cooldown and optional min/max bounds.
  //! @param value initial cooldown, in seconds
  //! @param min_value minimum allowed cooldown
  //! @param max_value maximum allowed cooldown
  AzazelFireballCooldown( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "AzazelFireballCooldown"
  [[nodiscard]] std::string class_name() const override { return "AzazelFireballCooldown"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_AZAZELFIREBALLCOOLDOWN_HPP__
