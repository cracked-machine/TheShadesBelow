#ifndef SRC_EVENTS_DROPWEAPONMODEVENT_HPP__
#define SRC_EVENTS_DROPWEAPONMODEVENT_HPP__

#include <Components/Player/WeaponModSlot.hpp>

namespace Game::Events
{

//! @brief Request to remove the mod installed in a weapon-mod socket and drop it into the world (e.g. by dragging it
//! off the weapon-mod overlay), on the free cell beside the player nearest to them. Nothing is dropped if there is
//! nowhere to put it. Handled by Sys::InventorySystem.
struct DropWeaponModEvent
{
  //! @brief Construct a new DropWeaponModEvent
  //! @param part The socket whose mod is dropped.
  explicit DropWeaponModEvent( Cmp::Player::WeaponModSlot::Part part )
      : m_part( part )
  {
  }

  //! @brief The socket whose mod is dropped.
  Cmp::Player::WeaponModSlot::Part m_part;
};

} // namespace Game::Events

#endif // SRC_EVENTS_DROPWEAPONMODEVENT_HPP__
