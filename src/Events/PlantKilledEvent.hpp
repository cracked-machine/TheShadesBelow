#ifndef SRC_EVENTS_PLANTKILLEDEVENT_HPP__
#define SRC_EVENTS_PLANTKILLEDEVENT_HPP__

#include <Systems/Stores/StoreKey.hpp>
#include <entt/entity/entity.hpp>

#include <utility>

namespace Game::Events
{

//! @brief Something took a plant's Cmp::Health to zero. PlantSystem drops one item of its destroy_action reward,
//! destroys the NPCs it spawned (e.g. a red campion's adders) and removes it.
//! - Cause::WEAPON (a player's shovel or arrow): the destroy_action is also applied to the player, with its side
//!   effects and sfx, and a shovel kill drops one of its forage_action reward items.
//! - Cause::GRAVE_DAMP (see Sys::GraveDampSystem): the player wasn't involved, so the plant just withers - no stats,
//!   side effects or sfx, and the reward is dropped beside it rather than picked up.
struct PlantKilledEvent
{
  //! @brief What killed the plant.
  enum class Cause
  {
    WEAPON,
    GRAVE_DAMP
  };

  //! @brief Construct a new PlantKilledEvent object
  //! @param plant_entity The Cmp::PlantMultiBlock entity that was killed.
  //! @param weapon The key of the weapon that made the killing hit, e.g. "item.shovel" or "item.longbow". Empty unless
  //! cause is Cause::WEAPON.
  //! @param cause What killed the plant.
  PlantKilledEvent( entt::entity plant_entity, Sys::ItemKey weapon, Cause cause = Cause::WEAPON )
      : m_plant_entity( plant_entity ),
        m_weapon( std::move( weapon ) ),
        m_cause( cause )
  {
  }

  //! @brief The Cmp::PlantMultiBlock entity that was killed.
  entt::entity m_plant_entity;
  //! @brief The key of the weapon that made the killing hit.
  Sys::ItemKey m_weapon;
  //! @brief What killed the plant.
  Cause m_cause{ Cause::WEAPON };
};

} // namespace Game::Events

#endif // SRC_EVENTS_PLANTKILLEDEVENT_HPP__
