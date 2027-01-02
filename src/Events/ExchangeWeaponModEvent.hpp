#ifndef SRC_EVENTS_EXCHANGEWEAPONMODEVENT_HPP__
#define SRC_EVENTS_EXCHANGEWEAPONMODEVENT_HPP__

#include <Components/Player/WeaponModSlot.hpp>

#include <cstdint>

namespace Game::Events
{

//! @brief Request to exchange the contents of an inventory slot and a weapon-mod socket (e.g. by dragging between them
//! in the weapon-mod overlay). This installs the slot's mod, removes the socket's mod into an empty slot, or swaps the
//! two. Refused if the slot holds anything but the socket part's mod (see Cmp::Player::WeaponModSlot::part_of), or if both
//! are empty. Handled by Sys::InventorySystem.
struct ExchangeWeaponModEvent
{
  //! @brief Construct a new ExchangeWeaponModEvent
  //! @param slot The inventory slot index.
  //! @param part The weapon-mod socket.
  ExchangeWeaponModEvent( uint8_t slot, Cmp::Player::WeaponModSlot::Part part )
      : m_slot( slot ),
        m_part( part )
  {
  }

  //! @brief The inventory slot index.
  uint8_t m_slot;
  //! @brief The weapon-mod socket.
  Cmp::Player::WeaponModSlot::Part m_part;
};

} // namespace Game::Events

#endif // SRC_EVENTS_EXCHANGEWEAPONMODEVENT_HPP__
