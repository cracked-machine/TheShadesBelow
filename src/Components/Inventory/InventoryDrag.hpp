#ifndef SRC_COMPONENTS_INVENTORY_INVENTORYDRAG_HPP__
#define SRC_COMPONENTS_INVENTORY_INVENTORYDRAG_HPP__

#include <cstdint>

namespace Game::Cmp
{

//! @brief On the player entity only while an inventory slot's item is being dragged. Sys::SceneInputRouter adds it when
//! a press lands on a non-empty slot (hit-tested against Cmp::PlayerInventorySlot::m_screen_rect) and removes it on the
//! release. Sys::HudOverlaySystem (or Sys::WeaponModOverlaySystem, while it is open) draws the dragged item under the
//! cursor, and Sys::InventorySystem records whether it could be dropped into the world.
//! Never carried to another scene (see Scene::RegistryTransfer).
struct InventoryDrag
{
  //! @brief The slot whose item is being dragged.
  uint8_t m_from_slot{ 0 };

  //! @brief Set by Sys::InventorySystem each frame: true if releasing the drag off the inventory would drop nothing, as
  //! there is no free cell beside the player (or a plant can't be replanted here).
  bool m_world_drop_blocked{ false };
};

} // namespace Game::Cmp

#endif // SRC_COMPONENTS_INVENTORY_INVENTORYDRAG_HPP__
