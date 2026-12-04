#ifndef SRC_SYSTEMS_CARTHORSESYSTEM_HPP__
#define SRC_SYSTEMS_CARTHORSESYSTEM_HPP__

#include <Events/LeaveLevelEvent.hpp>
#include <Events/PlayerActionEvent.hpp>
#include <SFML/System/Time.hpp>
#include <Systems/BaseSystem.hpp>

namespace Game::Sys
{

//! @brief The graveyard's cart and horse.
//! - Cart: facing it tags it with Cmp::Cart::BarrelOverlayOpen (drawn by CartOverlaySystem), and ACTIVATE moves one of
//!   the selected cadaver part into the first barrel without that part.
//! - Horse: ACTIVATE neighs, then refuses (Events::LeaveRefusedEvent) while every barrel is empty, or asks
//!   OverlayArbitrationSystem to open the "leave the graveyard?" prompt. Confirming the prompt sends
//!   Events::LeaveLevelEvent, which completes the level.
//!
//! Barrel order: barrels are filled, and drawn by CartOverlaySystem, in the Cmp::Cart::Barrel view order, so they fill
//! from the left. A barrel therefore holds at least the parts of every barrel after it.
class CartHorseSystem : public BaseSystem
{
public:
  //! @brief Construct a new Cart Horse System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  //! @param scenemanager_event_dispatcher To signal Events::SceneManagerEvent::Type::LEVEL_COMPLETE.
  CartHorseSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank, entt::dispatcher &scenemanager_event_dispatcher );

  //! @brief Advance the horse's cooldown, re-arm ACTIVATE once E is released, and tag each cart with Cmp::Cart::BarrelOverlayOpen while the player faces it.
  //! Only called while gameplay runs (not paused).
  //! @param dt
  void update( sf::Time dt );

private:
  //! @brief ACTIVATE: the horse, if the player faces it, otherwise the cart.
  //! @param ev
  void on_player_action( Events::PlayerActionEvent ev );

  //! @brief Complete the level: signal Events::SceneManagerEvent::Type::LEVEL_COMPLETE.
  void on_leave_level( const Events::LeaveLevelEvent &ev );

  //! @brief Activate the horse the player is facing, if any. The neigh is the activation's feedback, so it plays even if
  //! OverlayArbitrationSystem then refuses to open the prompt.
  //! @return true if the player is facing a horse, even when the activation is ignored (flying or cooling down).
  bool try_activate_horse();

  //! @brief Load the selected inventory item into the cart the player is facing, if any.
  void try_load_cart();

  //! @brief Move one of the selected inventory item into the first barrel whose matching cadaver part slot is empty. Does
  //! nothing if the item is not a cadaver part, or every barrel already holds that part.
  void transfer_selected_item();

  //! @brief True when no cart barrel holds a cadaver part, so the horse refuses to leave.
  [[nodiscard]] bool all_barrels_empty() const;

  //! @brief Special requirement to signal Events::SceneManagerEvent::Type::LEVEL_COMPLETE to the Scene Manager
  entt::dispatcher &m_scenemanager_event_dispatcher;

  //! @brief Minimum time between horse activations, so a held or repeated key doesn't re-trigger the neigh and prompt.
  static constexpr sf::Time kHorseCooldown{ sf::seconds( 1.f ) };

  //! @brief Time since the horse was last activated, capped at kHorseCooldown. Starts expired.
  sf::Time m_since_horse_activated{ kHorseCooldown };

  //! @brief ACTIVATE is sent every frame while E is held (SceneInputRouter polls the key), so only its first frame acts:
  //! set once handled, cleared by update() after a frame without ACTIVATE (the key was released).
  bool m_activate_held{ false };

  //! @brief An ACTIVATE arrived since the last update(), see m_activate_held.
  bool m_activate_seen{ false };
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_CARTHORSESYSTEM_HPP__
