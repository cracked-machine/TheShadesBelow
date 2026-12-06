#ifndef SRC_COMPONENTS_PLAYER_ITEMACTIVATED_HPP__
#define SRC_COMPONENTS_PLAYER_ITEMACTIVATED_HPP__

#include <Systems/Stores/StoreKey.hpp>

#include <entt/entity/entity.hpp>

namespace Game::Cmp::Player
{

//! @brief Mark the player as holding Space to activate the "requires_activation" item (items.json) in the selected slot.
//! @details Maintained each frame by Sys::InventorySystem: removed as soon as Space is released or another slot is
//! selected. Not carried across scenes. See Utils::Player::is_item_activated().
struct ItemActivated
{
  //! @brief The inventory slot entity that was selected when the item was activated.
  entt::entity slot{ entt::null };
  //! @brief The item that was activated: a slot refilled in place with another item is no longer activated.
  Sys::ItemKey item_type;
};

} // namespace Game::Cmp::Player

#endif // SRC_COMPONENTS_PLAYER_ITEMACTIVATED_HPP__
