#ifndef SRC_EVENTS_PLAYERACTIONEVENT_HPP__
#define SRC_EVENTS_PLAYERACTIONEVENT_HPP__

namespace Game::Events
{

//! @brief Signals that the player has performed a gameplay action, dispatched to whichever systems care about it.
struct PlayerActionEvent
{
  //! @brief The kind of action the player has performed.
  enum class GameActions {
    //! @brief Player placed a bomb at their location.
    PLACE_BOMB,
    //! @brief A grave bomb trap or grave trip wire was triggered: at the player's location, or at m_entt's position if set.
    TRIGGER_BOMB,
    //! @brief Generic interact action, e.g. altars, exits, healing springs, crypt objectives and chests.
    ACTIVATE,
    //! @brief Dig at diggable obstacles, plants, or graves near the player.
    DIG,
    //! @brief Hit the facing plant (e.g. a cobweb) with the held shovel, or forage it. Unlike DIG, leaves obstacles and
    //! graves alone: for scenes whose obstacles must not be dug through (crypt walls, ruin puzzle blocks).
    CUT_PLANT,
    //! @brief Smash the mouse-selected loot container (pot) the player faces with the held shovel. Unlike DIG, leaves
    //! obstacles alone: for scenes whose obstacles must not be dug through (the village's building walls).
    SMASH_POT,
    //! @brief Perform a melee (shovel) attack.
    ATTACK,
    //! @brief (E) Standing on a world item matching the selected slot's stack, pick it up into the stack. Otherwise drop
    //! one item from the selected slot's stack and, once the slot is empty, pick up the world item underfoot (excludes plants)
    SWAP_INVENTORY,
    //! @brief (Shift+E) Drop the selected slot's whole stack, onto a matching ground stack if standing on one. Never
    //! picks anything up
    SWAP_INVENTORY_ALL,
    //! @brief Select a moveable obstacle.
    SELECT_POSITION,
    //! @brief Deselect the currently selected moveable obstacle.
    DESELECT_POSITION,
    //! @brief Begin drawing/nocking the bow.
    DRAW_BOW,
    //! @brief Release the drawn bow, firing an arrow.
    RELEASE_BOW,
    //! @brief Abandon a bow draw or burr throw charge without firing.
    CANCEL_BOW,
    //! @brief Attempt to eat/drink the current inventory item.
    CONSUME,
    //! @brief Attempt to burn the nearest/facing plant object.
    BURN,
    //! @brief Activate key (Space) is held this frame: activates the selected "requires_activation" item (items.json),
    //! e.g. witchesbroom flight. See Sys::InventorySystem and Cmp::Player::ItemActivated.
    ACTIVATE_ITEM,
    //! @brief Left click (once per press): open or close the university room door under the mouse, if the player is near
    //! it. See Sys::UniversityRoomDoorSystem.
    TOGGLE_DOOR
  };

  //! @brief Construct a new PlayerActionEvent object
  //! @param act The action being performed.
  //! @param entt Optional entity associated with the action, e.g. the target of a DIG action; defaults to entt::null.
  explicit PlayerActionEvent( GameActions act, entt::entity entt = entt::null )
      : action( act ),
        m_entt( entt )
  {
  }

  //! @brief The action being performed.
  GameActions action;
  //! @brief Optional entity associated with the action; entt::null if not applicable.
  entt::entity m_entt;
};

} // namespace Game::Events

#endif // SRC_EVENTS_PLAYERACTIONEVENT_HPP__
