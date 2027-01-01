#ifndef SRC_COMPONENTS_PERSISTENT_SHOWDAMAGETEXT_HPP__
#define SRC_COMPONENTS_PERSISTENT_SHOWDAMAGETEXT_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Whether a weapon hit on a plant or NPC spawns a floating damage number (Cmp::DamagePopup). See
//! Utils::Player::apply_damage() and HudOverlaySystem::render_damage_popups().
class ShowDamageText : public BasePersistentScalar<bool>
{
public:
  //! @brief Construct the setting.
  //! @param value true to show damage numbers.
  ShowDamageText( bool value = false )
      : BasePersistentScalar<bool>( value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "ShowDamageText"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_SHOWDAMAGETEXT_HPP__
