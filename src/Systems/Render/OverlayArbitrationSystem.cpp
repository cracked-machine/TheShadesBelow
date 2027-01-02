#include <Components/Inventory/Grimoire.hpp>
#include <Components/SceneSettings/CurrentScene.hpp>
#include <Components/SceneSettings/Paused.hpp>
#include <Components/SceneSettings/ShowDebugStats.hpp>
#include <Events/OverlayEvent.hpp>
#include <Systems/Render/BarberOverlaySystem.hpp>
#include <Systems/Render/CartOverlaySystem.hpp>
#include <Systems/Render/DebugOverlaySystem.hpp>
#include <Systems/Render/GrimoireOverlaySystem.hpp>
#include <Systems/Render/HudOverlaySystem.hpp>
#include <Systems/Render/CompleteGraveyardPromptOverlaySystem.hpp>
#include <Systems/Render/OverlayArbitrationSystem.hpp>
#include <Systems/Render/PauseOverlaySystem.hpp>
#include <Systems/Render/QuitGamePromptOverlaySystem.hpp>
#include <Systems/Render/ShopOverlaySystem.hpp>
#include <Systems/Render/TooltipOverlaySystem.hpp>
#include <Systems/Render/WeaponModOverlaySystem.hpp>
#include <Systems/Stores/SystemStore.hpp>
#include <Utils/Profiling.hpp>
#include <Utils/Utils.hpp>

#include <algorithm>
#include <entt/entity/registry.hpp>
#include <imgui-SFML.h>
#include <spdlog/spdlog.h>

namespace Game::Sys
{

namespace
{

//! @brief The `enabled` flag of a singleton scene setting, or false if the scene has none (e.g. a menu scene, or a
//! registry being torn down).
template <typename SceneSetting>
bool setting_enabled( entt::registry &reg )
{
  auto view = reg.view<SceneSetting>();
  if ( view.empty() ) { return false; }
  return view.template get<SceneSetting>( view.front() ).enabled;
}

//! @brief True if the player's grimoire is open.
bool grimoire_open( entt::registry &reg )
{
  auto view = reg.view<Cmp::Grimoire>();
  if ( view.empty() ) { return false; }
  return view.get<Cmp::Grimoire>( view.front() ).is_enabled;
}

} // namespace

OverlayArbitrationSystem::OverlayArbitrationSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank, Store &sys )
    : BaseSystem( reg, window, sound_bank ),
      m_sys( sys )
{
  std::ignore = get_systems_event_queue().sink<Events::OverlayEvent>().connect<&OverlayArbitrationSystem::on_overlay_event>( this );
}

void OverlayArbitrationSystem::update( sf::Time dt, sf::Time world_dt )
{
  m_grimoire_toggle_debounce += dt;

  begin_frame( dt );

  PROFILED( m_sys.find<Store::Type::HudOverlaySystem>().update( world_dt ) );
  if ( has_shop() ) { PROFILED( m_sys.find<Store::Type::ShopOverlaySystem>().update( dt ) ); }
  // the heal menu hides itself while a modal overlay is open
  if ( has_barber() ) { PROFILED( m_sys.find<Store::Type::BarberOverlaySystem>().update( dt ) ); }
  if ( has_level_depth() ) { PROFILED( m_sys.find<Store::Type::HudOverlaySystem>().render_level_depth() ); }
  if ( has_cart_overlay() ) { PROFILED( m_sys.find<Store::Type::CartOverlaySystem>().update( dt ) ); }
  if ( has_leave_prompt() ) { PROFILED( m_sys.find<Store::Type::CompleteGraveyardPromptOverlaySystem>().update( dt ) ); }
  if ( has_quit_prompt() ) { PROFILED( m_sys.find<Store::Type::QuitGamePromptOverlaySystem>().update( dt ) ); }
  // the tooltip countdown stops while the pause menu or grimoire is open, but not during its own (tooltip) pause
  if ( const Modal modal = active_modal( reg() ); modal == Modal::NONE or modal == Modal::TOOLTIP )
  {
    PROFILED( m_sys.find<Store::Type::TooltipOverlaySystem>().update( dt ) );
  }
  // real dt even while paused, so the grimoire can still be paged
  if ( has_grimoire() ) { PROFILED( m_sys.find<Store::Type::GrimoireOverlaySystem>().update( dt ) ); }
  if ( has_weapon_mod() ) { PROFILED( m_sys.find<Store::Type::WeaponModOverlaySystem>().update( dt ) ); }
  PROFILED( m_sys.find<Store::Type::PauseOverlaySystem>().update( dt ) );
  // the debug visualisations are hidden while paused
  if ( not is_paused() ) { PROFILED( m_sys.find<Store::Type::DebugOverlaySystem>().update( dt ) ); }

  end_frame();
}

OverlayArbitrationSystem::Modal OverlayArbitrationSystem::active_modal( entt::registry &reg )
{
  const auto reason = BaseOverlaySystem::get_pause_reason( reg );
  if ( reason == Cmp::SceneSettings::Paused::Reason::PAUSEMENU ) { return Modal::PAUSEMENU; }
  if ( grimoire_open( reg ) ) { return Modal::GRIMOIRE; }
  if ( reason == Cmp::SceneSettings::Paused::Reason::WEAPON_MOD ) { return Modal::WEAPON_MOD; }
  if ( reason == Cmp::SceneSettings::Paused::Reason::COMPLETE_GRAVEYARD_PROMPT ) { return Modal::COMPLETE_GRAVEYARD_PROMPT; }
  if ( reason == Cmp::SceneSettings::Paused::Reason::QUIT_GAME_PROMPT ) { return Modal::QUIT_GAME_PROMPT; }
  if ( reason == Cmp::SceneSettings::Paused::Reason::TOOLTIP ) { return Modal::TOOLTIP; }
  return Modal::NONE;
}

bool OverlayArbitrationSystem::can_open_modal( entt::registry &reg )
{
  return active_modal( reg ) == Modal::NONE and not setting_enabled<Cmp::SceneSettings::ShowDebugStats>( reg );
}

bool OverlayArbitrationSystem::debug_panels_visible( entt::registry &reg )
{
  return setting_enabled<Cmp::SceneSettings::ShowDebugStats>( reg ) and active_modal( reg ) == Modal::NONE;
}

bool OverlayArbitrationSystem::hover_allowed( entt::registry &reg )
{
  return active_modal( reg ) == Modal::NONE and not setting_enabled<Cmp::SceneSettings::ShowDebugStats>( reg );
}

void OverlayArbitrationSystem::on_overlay_event( const Events::OverlayEvent &ev )
{
  using Action = Events::OverlayEvent::OverlayActions;
  switch ( ev.action )
  {
    case Action::PAUSE_TOGGLE:
      toggle_pause();
      break;
    case Action::GRIMOIRE_TOGGLE:
      toggle_grimoire();
      break;
    case Action::WEAPON_MOD_TOGGLE:
      toggle_weapon_mod();
      break;
    case Action::DEBUG_TOGGLE:
      toggle_debug();
      break;
    case Action::GRIMOIRE_PREV:
    case Action::GRIMOIRE_NEXT:
      // page turning is handled by GrimoireOverlaySystem
      break;
    case Action::HEAL_PREV:
    case Action::HEAL_NEXT:
    case Action::HEAL_PURCHASE:
      // the heal menu is handled by BarberOverlaySystem
      break;
    case Action::COMPLETE_GRAVEYARD_PROMPT_OPEN:
      open_leave_prompt();
      break;
    case Action::QUIT_GAME_PROMPT_OPEN:
      open_quit_prompt();
      break;
    case Action::PROMPT_PREV:
    case Action::PROMPT_NEXT:
    case Action::PROMPT_CONFIRM:
    case Action::PROMPT_YES:
    case Action::PROMPT_NO:
      // the open prompt's own controls are handled by YesNoModalOverlaySystem
      break;
  }
}

void OverlayArbitrationSystem::toggle_pause()
{
  auto &pause = m_sys.find<Store::Type::PauseOverlaySystem>();
  if ( pause.is_open() ) { pause.close(); }
  else if ( can_open_modal( reg() ) ) { pause.open(); }
}

void OverlayArbitrationSystem::toggle_grimoire()
{
  constexpr float kToggleDebounceThreshold = 1.f;
  if ( m_grimoire_toggle_debounce.asSeconds() < kToggleDebounceThreshold ) { return; }

  auto &grimoire = m_sys.find<Store::Type::GrimoireOverlaySystem>();
  if ( grimoire.is_open() ) { grimoire.close(); }
  else if ( can_open_modal( reg() ) and has_grimoire() ) { grimoire.open(); }
  else { return; }
  m_grimoire_toggle_debounce = sf::Time::Zero;
}

void OverlayArbitrationSystem::toggle_weapon_mod()
{
  auto &weapon_mod = m_sys.find<Store::Type::WeaponModOverlaySystem>();
  if ( weapon_mod.is_open() ) { weapon_mod.close(); }
  else if ( can_open_modal( reg() ) and has_weapon_mod() ) { weapon_mod.open(); }
}

void OverlayArbitrationSystem::open_leave_prompt()
{
  if ( not can_open_modal( reg() ) or not has_leave_prompt() ) { return; }
  m_sys.find<Store::Type::CompleteGraveyardPromptOverlaySystem>().open();
}

void OverlayArbitrationSystem::toggle_debug()
{
  if ( active_modal( reg() ) != Modal::NONE ) { return; }
  auto debug_view = reg().view<Cmp::SceneSettings::ShowDebugStats>();
  if ( debug_view.empty() ) { return; }
  bool &show_debug_stats = debug_view.get<Cmp::SceneSettings::ShowDebugStats>( debug_view.front() ).enabled;
  show_debug_stats = not show_debug_stats;
  SPDLOG_INFO( "Show debug stats is now {}", show_debug_stats ? "ENABLED" : "DISABLED" );
}

void OverlayArbitrationSystem::begin_frame( sf::Time dt )
{
  // ImGui asserts on a non-positive DeltaTime, so never hand it a zero frame time
  ImGui::SFML::Update( m_window, std::max( dt, sf::microseconds( 1 ) ) );
}

void OverlayArbitrationSystem::end_frame() { ImGui::SFML::Render( m_window ); }

bool OverlayArbitrationSystem::is_paused() { return BaseOverlaySystem::get_pause_reason( reg() ) == Cmp::SceneSettings::Paused::Reason::PAUSEMENU; }

bool OverlayArbitrationSystem::has_shop() { return Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::SHOP ); }


bool OverlayArbitrationSystem::has_barber() { return Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::BARBER_SURGEON ); }

bool OverlayArbitrationSystem::has_grimoire() { return Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::GRAVEYARD ); }

bool OverlayArbitrationSystem::has_weapon_mod()
{
  using Cmp::SceneSettings::SceneId;
  return Utils::is_current_scene( reg(), SceneId::GRAVEYARD ) or Utils::is_current_scene( reg(), SceneId::CRYPT ) or
         Utils::is_current_scene( reg(), SceneId::RUIN_UPPER_FLOOR ) or Utils::is_current_scene( reg(), SceneId::RUIN_LOWER_FLOOR ) or
         Utils::is_current_scene( reg(), SceneId::BARBER_SURGEON ) or Utils::is_current_scene( reg(), SceneId::VILLAGE ) or
         Utils::is_current_scene( reg(), SceneId::UNIVERSITY ) or Utils::is_current_scene( reg(), SceneId::SHOP );
}

bool OverlayArbitrationSystem::has_level_depth()
{
  return Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::GRAVEYARD ) or
         Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::VILLAGE );
}

bool OverlayArbitrationSystem::has_cart_overlay()
{
  // CartHorseSystem only refreshes Cmp::Cart::BarrelOverlayOpen while gameplay runs, so hide the row under any modal
  return Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::GRAVEYARD ) and active_modal( reg() ) == Modal::NONE;
}

void OverlayArbitrationSystem::open_quit_prompt()
{
  if ( not can_open_modal( reg() ) or not has_quit_prompt() ) { return; }
  m_sys.find<Store::Type::QuitGamePromptOverlaySystem>().open();
}

bool OverlayArbitrationSystem::has_quit_prompt()
{
  return Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::GRAVEYARD ) or
         Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::VILLAGE ) or
         Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::UNIVERSITY ) or
         Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::SHOP );
}

bool OverlayArbitrationSystem::has_leave_prompt() { return Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::GRAVEYARD ); }

} // namespace Game::Sys
