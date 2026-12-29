#ifndef SRC_EVENTS_ADDINVENTORYEVENT_HPP__
#define SRC_EVENTS_ADDINVENTORYEVENT_HPP__

#include <Systems/Stores/StoreKey.hpp>

#include <cstdint>
#include <optional>
#include <utility>

namespace Game::Events
{

//! @brief Requests that a new item be created directly in a player inventory slot.
struct AddInventoryEvent
{

  //! @brief Construct a new AddInventoryEvent object
  //! @param item Item identifier, e.g. "item.shovel". See res/json/items.json.
  //! @param slot The inventory slot to put it in; the selected slot if not given.
  explicit AddInventoryEvent( Sys::ItemKey item, std::optional<std::uint8_t> slot = std::nullopt )
      : m_item( std::move( item ) ),
        m_slot( slot )
  {
  }

  //! @brief Item identifier of the item to create.
  Sys::ItemKey m_item;
  //! @brief The inventory slot to put it in; the selected slot if std::nullopt.
  std::optional<std::uint8_t> m_slot;
};

} // namespace Game::Events

#endif // SRC_EVENTS_ADDINVENTORYEVENT_HPP__
