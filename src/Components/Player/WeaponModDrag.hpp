#ifndef SRC_CMPS_PLAYER_WEAPONMODDRAG_HPP_
#define SRC_CMPS_PLAYER_WEAPONMODDRAG_HPP_

#include <Components/Player/WeaponModSlot.hpp>

namespace Game::Cmp::Player
{

//! @brief On the player entity only while an installed weapon mod is being dragged out of its socket in the weapon-mod
//! overlay. Sys::SceneInputRouter adds it on the press and removes it on the release; Sys::WeaponModOverlaySystem draws
//! the dragged mod under the cursor. Never carried to another scene (see Scene::RegistryTransfer).
struct WeaponModDrag
{
  //! @brief The socket whose mod is being dragged.
  WeaponModSlot::Part m_from_part;
};

} // namespace Game::Cmp::Player

#endif // SRC_CMPS_PLAYER_WEAPONMODDRAG_HPP_
