#ifndef SRC_SYSTEMS_RENDER_OVERLAYARBITRATIONSYSTEM_HPP__
#define SRC_SYSTEMS_RENDER_OVERLAYARBITRATIONSYSTEM_HPP__

#include <Systems/BaseSystem.hpp>

#include <SFML/System/Time.hpp>
#include <entt/entity/fwd.hpp>

// clang-format off
namespace Game::Events { struct OverlayEvent; }
// clang-format on

namespace Game::Sys
{

class Store;

//! @brief Decides which overlays (see BaseOverlaySystem) are open and which run each frame, and gives them one shared ImGui
//! frame.
//!
//! - Opens and closes the modal overlays (pause, grimoire, weapon mod, leave and quit prompts) and toggles the F3 debug panels on Events::OverlayEvent,
//!   applying the modal policy (see can_open_modal()).
//! - Each gameplay frame, update() begins the ImGui frame, runs every overlay the current scene has, in draw order, and
//!   renders the ImGui frame. Running an ImGui frame every frame keeps ImGui's input queue from piling up, so overlays
//!   never have to flush it when they close.
class OverlayArbitrationSystem : public BaseSystem
{
public:
  //! @brief The modal overlays. While one is open, gameplay is paused and no other can open.
  enum class Modal {
    //! @brief No modal overlay is open.
    NONE,
    //! @brief The pause menu (Cmp::SceneSettings::Paused::Reason::PAUSEMENU) is open.
    PAUSEMENU,
    //! @brief The grimoire overlay (Cmp::Grimoire::is_enabled) is open.
    GRIMOIRE,
    //! @brief The weapon-mod overlay (Cmp::SceneSettings::Paused::Reason::WEAPON_MOD) is open.
    WEAPON_MOD,
    //! @brief A pausing tooltip (Cmp::SceneSettings::Paused::Reason::TOOLTIP) is shown. Only Enter, which dismisses it,
    //! gets through; it resumes by itself when the tooltip expires.
    TOOLTIP,
    //! @brief The "leave the graveyard?" prompt (Cmp::SceneSettings::Paused::Reason::COMPLETE_GRAVEYARD_PROMPT) is open.
    COMPLETE_GRAVEYARD_PROMPT,
    //! @brief The "quit to the title screen?" prompt (Cmp::SceneSettings::Paused::Reason::QUIT_GAME_PROMPT) is open.
    QUIT_GAME_PROMPT
  };

  //! @brief Construct a new Overlay Arbitration System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  //! @param sys The system store, to look up the overlay systems.
  OverlayArbitrationSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank, Store &sys );

  //! @brief Run the current scene's overlays in draw order inside one shared ImGui frame: HUD, shop, heal menus, level depth,
  //! cart barrels, leave and quit prompts, tooltip, grimoire, weapon mod, pause and debug. Call from each gameplay scene's do_update() after RenderGameSystem::render_game().
  //! @param dt Real frame time, for ImGui and the overlays that run while paused.
  //! @param world_dt World frame time (zero while paused), for the HUD.
  void update( sf::Time dt, sf::Time world_dt );

  //! @brief The open modal overlay. The pause menu wins over the grimoire, which wins over the weapon-mod overlay, the
  //! leave/quit prompts and a pausing tooltip (these share the pause reason, so they are never open together).
  //! @param reg
  [[nodiscard]] static Modal active_modal( entt::registry &reg );

  //! @brief True if a modal overlay may open: no modal overlay is open and the F3 debug panels are hidden.
  //! @param reg
  [[nodiscard]] static bool can_open_modal( entt::registry &reg );

  //! @brief True if the F3 debug panels are shown: Cmp::SceneSettings::ShowDebugStats is on and no modal overlay is open.
  //! @param reg
  [[nodiscard]] static bool debug_panels_visible( entt::registry &reg );

  //! @brief True if the grimoire hover overlay may show: no modal overlay is open and the F3 debug panels are hidden.
  //! @param reg
  [[nodiscard]] static bool hover_allowed( entt::registry &reg );

private:
  //! @brief Open/close the modal overlays and toggle the debug panels, applying the modal policy. GRIMOIRE_PREV/NEXT are
  //! handled by GrimoireOverlaySystem.
  //! @param ev
  void on_overlay_event( const Events::OverlayEvent &ev );

  //! @brief Toggle the pause overlay. Opening is refused unless can_open_modal().
  void toggle_pause();

  //! @brief Toggle the grimoire overlay, debounced. Opening is refused unless can_open_modal() and the scene has a grimoire.
  void toggle_grimoire();

  //! @brief Toggle the weapon-mod overlay. Opening is refused unless can_open_modal() and the scene has the overlay.
  void toggle_weapon_mod();

  //! @brief Toggle the F3 debug panels (Cmp::SceneSettings::ShowDebugStats). Refused while a modal overlay is open.
  void toggle_debug();

  //! @brief Begin the shared ImGui frame.
  //! @param dt
  void begin_frame( sf::Time dt );

  //! @brief Render the shared ImGui frame on top of everything drawn so far.
  void end_frame();

  //! @brief True while the pause menu is open (Cmp::SceneSettings::Paused::Reason::PAUSEMENU).
  [[nodiscard]] bool is_paused();

  //! @brief True if the current scene has the shop overlay.
  [[nodiscard]] bool has_shop();

  //! @brief True if the current scene has the barber surgeon heal menu.
  [[nodiscard]] bool has_barber();

  //! @brief True if the current scene has the grimoire overlay (open book and hover).
  [[nodiscard]] bool has_grimoire();

  //! @brief True if the current scene has the weapon-mod overlay.
  [[nodiscard]] bool has_weapon_mod();

  //! @brief True if the current scene shows the level depth banner. Only GraveyardScene and VillageScene advance its display timer.
  [[nodiscard]] bool has_level_depth();

  //! @brief True if the current scene has the cart barrel overlay and no modal overlay is open.
  [[nodiscard]] bool has_cart_overlay();

  //! @brief True if the current scene has the "leave the graveyard?" prompt.
  [[nodiscard]] bool has_leave_prompt();

  //! @brief Open the "leave the graveyard?" prompt. Refused unless can_open_modal() and the scene has the prompt.
  void open_leave_prompt();

  //! @brief True if the current scene has the "quit to the title screen?" prompt: the scenes Escape quits to the title
  //! from (graveyard, village, shop).
  [[nodiscard]] bool has_quit_prompt();

  //! @brief Open the "quit to the title screen?" prompt. Refused unless can_open_modal() and the scene has the prompt.
  void open_quit_prompt();

  //! @brief The system store, to look up the overlay systems. They all exist once the store is constructed.
  Store &m_sys;

  //! @brief Time since the grimoire was last toggled, used to debounce rapid toggling.
  sf::Time m_grimoire_toggle_debounce;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_RENDER_OVERLAYARBITRATIONSYSTEM_HPP__
