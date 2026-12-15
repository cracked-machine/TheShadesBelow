#ifndef SRC_EVENTS_PLANTKILLEDEVENT_HPP__
#define SRC_EVENTS_PLANTKILLEDEVENT_HPP__

#include <Systems/Stores/StoreKey.hpp>
#include <entt/entity/entity.hpp>

#include <utility>

namespace Game::Events
{

//! @brief A player weapon hit (shovel or arrow) took a plant's Cmp::Health to zero. PlantSystem applies the plant's
//! destroy_action: drops its reward, triggers its side effects and removes it. A plant killed by the shovel also drops
//! one of its forage_action reward items.
struct PlantKilledEvent
{
  //! @brief Construct a new PlantKilledEvent object
  //! @param plant_entity The Cmp::PlantMultiBlock entity that was killed.
  //! @param weapon The key of the weapon that made the killing hit, e.g. "item.shovel" or "item.longbow".
  PlantKilledEvent( entt::entity plant_entity, Sys::ItemKey weapon )
      : m_plant_entity( plant_entity ),
        m_weapon( std::move( weapon ) )
  {
  }

  //! @brief The Cmp::PlantMultiBlock entity that was killed.
  entt::entity m_plant_entity;
  //! @brief The key of the weapon that made the killing hit.
  Sys::ItemKey m_weapon;
};

} // namespace Game::Events

#endif // SRC_EVENTS_PLANTKILLEDEVENT_HPP__
