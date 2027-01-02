
#include <Audio/SoundBank.hpp>
#include <Components/Cart/Barrel.hpp>
#include <Components/Direction.hpp>
#include <Components/Inventory/InventoryDrag.hpp>
#include <Components/Inventory/PlayerInventorySlot.hpp>
#include <Components/Particle/SpriteOwner.hpp>
#include <Components/Persistent/MaxLevelDepth.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Player/LevelDepth.hpp>
#include <Components/Player/WeaponModDrag.hpp>
#include <Components/Player/WeaponModSlot.hpp>
#include <Components/Player/WeaponMods.hpp>
#include <Components/Player/Wealth.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/SceneSettings/CollisionDetection.hpp>
#include <Components/SceneSettings/ContinueAllowed.hpp>
#include <Components/SceneSettings/CurrentScene.hpp>
#include <Components/SceneSettings/FullMapView.hpp>
#include <Components/SceneSettings/Shaders.hpp>
#include <Components/SceneSettings/ShowNavmesh.hpp>
#include <Components/SceneSettings/ShowPathFinding.hpp>
#include <Components/Stats/BaseAction.hpp>
#include <Components/Toxicity/Toxidrome.hpp>
#include <Events/BuyShopItemEvent.hpp>
#include <Events/CryptRoomEvent.hpp>
#include <Events/DismissTooltipEvent.hpp>
#include <Events/DropInventorySlotEvent.hpp>
#include <Events/DropWeaponModEvent.hpp>
#include <Events/ExchangeWeaponModEvent.hpp>
#include <Events/LoadSettingsEvent.hpp>
#include <Events/MoveInventorySlotEvent.hpp>
#include <Events/OverlayEvent.hpp>
#include <Events/PlayerActionEvent.hpp>
#include <Events/PlayerMortalityEvent.hpp>
#include <Events/SelectInventorySlotEvent.hpp>
#include <Factory/PlayerFactory.hpp>
#include <Factory/ToxicityFactory.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SceneControl/Events/ProcessBarberSurgeonSceneInputEvent.hpp>
#include <SceneControl/Events/ProcessCryptSceneInputEvent.hpp>
#include <SceneControl/Events/ProcessGameCompleteSceneInputEvent.hpp>
#include <SceneControl/Events/ProcessGameoverSceneInputEvent.hpp>
#include <SceneControl/Events/ProcessGraveyardSceneInputEvent.hpp>
#include <SceneControl/Events/ProcessLevelCompleteSceneInputEvent.hpp>
#include <SceneControl/Events/ProcessRuinSceneLowerInputEvent.hpp>
#include <SceneControl/Events/ProcessRuinSceneUpperInputEvent.hpp>
#include <SceneControl/Events/ProcessSettingsMenuSceneInputEvent.hpp>
#include <SceneControl/Events/ProcessShopSceneInputEvent.hpp>
#include <SceneControl/Events/ProcessTitleSceneInputEvent.hpp>
#include <SceneControl/Events/ProcessUniversitySceneInputEvent.hpp>
#include <SceneControl/Events/ProcessVillageSceneInputEvent.hpp>
#include <SceneControl/Events/SceneManagerEvent.hpp>
#include <SceneControl/SceneInputRouter.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/OverlayArbitrationSystem.hpp>
#include <Systems/ShopSystem.hpp>
#include <Systems/Stores/SystemStore.hpp>
#include <Systems/UniversityRoomDoorSystem.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <algorithm>
#include <array>
#include <imgui-SFML.h>
#include <imgui.h>
#include <vector>

namespace Game::Sys
{

SceneInputRouter::SceneInputRouter(
    entt::registry &reg, sf::RenderWindow &m_window, Audio::SoundBank &sound_bank, entt::dispatcher &nav_event_dispatcher,
    entt::dispatcher &scenemanager_event_dispatcher
)
    : Sys::BaseSystem( reg, m_window, sound_bank ),
      m_nav_event_dispatcher( nav_event_dispatcher ),
      m_scenemanager_event_dispatcher( scenemanager_event_dispatcher )
{
  // clang-format off
  m_nav_event_dispatcher.sink<Events::ProcessTitleSceneInputEvent>().connect<&SceneInputRouter::title_scene_input_handler>( this );
  m_nav_event_dispatcher.sink<Events::ProcessSettingsMenuSceneInputEvent>().connect<&SceneInputRouter::settings_scene_state_handler>( this );
  m_nav_event_dispatcher.sink<Events::ProcessGraveyardSceneInputEvent>().connect<&SceneInputRouter::graveyard_scene_state_handler>(this );
  m_nav_event_dispatcher.sink<Events::ProcessVillageSceneInputEvent>().connect<&SceneInputRouter::village_scene_state_handler>( this );
  m_nav_event_dispatcher.sink<Events::ProcessUniversitySceneInputEvent>().connect<&SceneInputRouter::university_scene_state_handler>( this );
  m_nav_event_dispatcher.sink<Events::ProcessGameoverSceneInputEvent>().connect<&SceneInputRouter::game_over_scene_state_handler>(this );
  m_nav_event_dispatcher.sink<Events::ProcessGameCompleteSceneInputEvent>().connect<&SceneInputRouter::game_complete_scene_state_handler>( this );
  m_nav_event_dispatcher.sink<Events::ProcessLevelCompleteSceneInputEvent>().connect<&SceneInputRouter::level_complete_scene_state_handler>( this );
  m_nav_event_dispatcher.sink<Events::ProcessCryptSceneInputEvent>().connect<&SceneInputRouter::crypt_scene_state_handler>( this );
  m_nav_event_dispatcher.sink<Events::ProcessBarberSurgeonSceneInputEvent>().connect<&SceneInputRouter::barber_surgeon_scene_state_handler>( this );
  m_nav_event_dispatcher.sink<Events::ProcessRuinSceneLowerInputEvent>().connect<&SceneInputRouter::ruin_scene_state_handler>( this );
  m_nav_event_dispatcher.sink<Events::ProcessRuinSceneUpperInputEvent>().connect<&SceneInputRouter::ruin_scene_state_handler>( this );
  m_nav_event_dispatcher.sink<Events::ProcessShopSceneInputEvent>().connect<&SceneInputRouter::shop_scene_state_handler>( this );
  // clang-format on
}

void SceneInputRouter::title_scene_input_handler()
{
  using namespace sf::Keyboard;
  while ( const std::optional event = m_window.pollEvent() )
  {
    if ( dispatch_common_window_event( *event ) ) continue;
    if ( const auto *keyPressed = event->getIf<sf::Event::KeyPressed>() )
    {
      if ( keyPressed->scancode == sf::Keyboard::Scancode::Enter ) { enqueue( Events::SceneManagerEvent::Type::START_GAME ); }
      else if ( keyPressed->scancode == sf::Keyboard::Scancode::Q ) { enqueue( Events::SceneManagerEvent::Type::EXIT_GAME ); }
      else if ( keyPressed->scancode == sf::Keyboard::Scancode::S ) { enqueue( Events::SceneManagerEvent::Type::SETTINGS_MENU ); }
    }
  }
}

void SceneInputRouter::settings_scene_state_handler()
{
  using namespace sf::Keyboard;
  while ( const std::optional event = m_window.pollEvent() )
  {
    // Only scenes that actually pump an ImGui frame (via ImGui::SFML::Update/Render in
    // RenderMenuSystem) may forward events here. Feeding events into ImGui's queue while
    // no NewFrame() is being called lets them pile up and get replayed onto menu widgets
    // the next time a menu opens - which looks like widgets changing on their own.
    ImGui::SFML::ProcessEvent( m_window, *event );
    if ( dispatch_common_window_event( *event ) ) continue;
    // while a text box (the settings search bar) has focus, keys are text - not menu shortcuts.
    // Esc then only defocuses the text box; a second Esc leaves the menu.
    if ( ImGui::GetIO().WantTextInput ) continue;
    if ( const auto *keyPressed = event->getIf<sf::Event::KeyPressed>() )
    {
      if ( keyPressed->scancode == sf::Keyboard::Scancode::Escape ) { enqueue( Events::SceneManagerEvent::Type::EXIT_SETTINGS_MENU ); }
      else if ( keyPressed->scancode == sf::Keyboard::Scancode::U ) { get_systems_event_queue().trigger( Events::LoadSettingsEvent() ); }
    }
  }
}

void SceneInputRouter::graveyard_scene_state_handler()
{
  if ( is_paused() )
  {
    pause_overlay_input_handler();
    return;
  }
  if ( is_grimoire_open() )
  {
    grimoire_overlay_input_handler();
    return;
  }
  if ( is_weapon_mod_open() )
  {
    weapon_mod_overlay_input_handler();
    return;
  }
  if ( is_yes_no_prompt_open() )
  {
    yes_no_prompt_input_handler();
    return;
  }
  m_confirm_key = ConfirmKey::UNKNOWN;
  if ( is_tooltip_paused() )
  {
    tooltip_pause_input_handler();
    return;
  }

  using namespace sf::Keyboard;
  while ( const std::optional event = m_window.pollEvent() )
  {
    forward_to_imgui( *event );
    if ( dispatch_common_window_event( *event ) ) continue;
    if ( is_mouse_event( *event ) and imgui_wants_mouse() ) continue;
    process_inventory_slot_input( *event, /*number_keys=*/true );
    if ( process_inventory_drag( *event ) ) continue;
    if ( const auto *keyReleased = event->getIf<sf::Event::KeyReleased>() )
    {
      try_handle_debug_key( keyReleased->scancode );
      if ( keyReleased->scancode == sf::Keyboard::Scancode::Enter ) { get_systems_event_queue().trigger( Events::DismissTooltipEvent() ); }
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::Home ) { toggle_particle_test( true ); }
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::End ) { toggle_particle_test( false ); }
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::Escape ) { request_quit_prompt(); }
    }
    else if ( const auto *keyPressed = event->getIf<sf::Event::KeyPressed>() )
    {
      if ( keyPressed->scancode == sf::Keyboard::Scancode::P ) { toggle_pause(); }
      else if ( keyPressed->scancode == sf::Keyboard::Scancode::H ) { toggle_weapon_mod(); }
    }
    else if ( const auto *mouseReleased = event->getIf<sf::Event::MouseButtonReleased>() )
    {
      if ( mouseReleased->button == sf::Mouse::Button::Left )
      {
        get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::RELEASE_BOW ) );
      }
    }
    else if ( const auto *mousePressed = event->getIf<sf::Event::MouseButtonPressed>() )
    {
      if ( mousePressed->button == sf::Mouse::Button::Left )
      {
        get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::DRAW_BOW ) );
      }
    }
  }

  process_move_keys();

  if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::Space ) )
  {
    // no conflict: bombs need item.bomb in the inventory slot, activation needs a "requires_activation" item
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::PLACE_BOMB ) );
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ACTIVATE_ITEM ) );
  }
  process_grimoire_keys();
  if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::F ) )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::CONSUME ) );
  }
  if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::E ) )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ACTIVATE ) );
    get_systems_event_queue().trigger( Events::PlayerActionEvent( swap_inventory_action() ) );
  }
  if ( not imgui_wants_mouse() and not mouse_on_inventory() and sf::Mouse::isButtonPressed( sf::Mouse::Button::Left ) )
  {
    // get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::DRAW_BOW ) );
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::BURN ) );
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ATTACK ) );
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::DIG ) );
  }
}

void SceneInputRouter::village_scene_state_handler()
{
  if ( is_paused() )
  {
    pause_overlay_input_handler();
    return;
  }
  if ( is_weapon_mod_open() )
  {
    weapon_mod_overlay_input_handler();
    return;
  }
  if ( is_yes_no_prompt_open() )
  {
    yes_no_prompt_input_handler();
    return;
  }
  m_confirm_key = ConfirmKey::UNKNOWN;
  if ( is_tooltip_paused() )
  {
    tooltip_pause_input_handler();
    return;
  }

  using namespace sf::Keyboard;
  while ( const std::optional event = m_window.pollEvent() )
  {
    forward_to_imgui( *event );
    if ( dispatch_common_window_event( *event ) ) continue;
    if ( is_mouse_event( *event ) and imgui_wants_mouse() ) continue;
    process_inventory_slot_input( *event, /*number_keys=*/true );
    if ( process_inventory_drag( *event ) ) continue;
    if ( const auto *keyReleased = event->getIf<sf::Event::KeyReleased>() )
    {
      try_handle_debug_key( keyReleased->scancode );
      if ( keyReleased->scancode == sf::Keyboard::Scancode::Enter ) { get_systems_event_queue().trigger( Events::DismissTooltipEvent() ); }
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::Escape ) { request_quit_prompt(); }
    }
    else if ( const auto *keyPressed = event->getIf<sf::Event::KeyPressed>() )
    {
      if ( keyPressed->scancode == sf::Keyboard::Scancode::P ) { toggle_pause(); }
      else if ( keyPressed->scancode == sf::Keyboard::Scancode::H ) { toggle_weapon_mod(); }
    }
  }

  process_move_keys();

  // activate the selected "requires_activation" item, e.g. witchesbroom flight (the village runs FlyingSystem)
  if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::Space ) )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ACTIVATE_ITEM ) );
  }
  if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::E ) )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ACTIVATE ) );
    get_systems_event_queue().trigger( Events::PlayerActionEvent( swap_inventory_action() ) );
  }
  if ( not imgui_wants_mouse() and not mouse_on_inventory() and sf::Mouse::isButtonPressed( sf::Mouse::Button::Left ) )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ATTACK ) );
    // the building pots. Not DIG, which would dig through the building walls
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::SMASH_POT ) );
  }
}

void SceneInputRouter::university_scene_state_handler()
{
  if ( is_paused() )
  {
    pause_overlay_input_handler();
    return;
  }
  if ( is_weapon_mod_open() )
  {
    weapon_mod_overlay_input_handler();
    return;
  }
  if ( is_yes_no_prompt_open() )
  {
    yes_no_prompt_input_handler();
    return;
  }
  m_confirm_key = ConfirmKey::UNKNOWN;
  if ( is_tooltip_paused() )
  {
    tooltip_pause_input_handler();
    return;
  }

  using namespace sf::Keyboard;
  while ( const std::optional event = m_window.pollEvent() )
  {
    forward_to_imgui( *event );
    if ( dispatch_common_window_event( *event ) ) continue;
    if ( is_mouse_event( *event ) and imgui_wants_mouse() ) continue;
    process_inventory_slot_input( *event, /*number_keys=*/true );
    if ( process_inventory_drag( *event ) ) continue;
    if ( const auto *keyReleased = event->getIf<sf::Event::KeyReleased>() )
    {
      try_handle_debug_key( keyReleased->scancode );
      if ( keyReleased->scancode == sf::Keyboard::Scancode::Enter ) { get_systems_event_queue().trigger( Events::DismissTooltipEvent() ); }
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::Escape ) { request_quit_prompt(); }
    }
    else if ( const auto *keyPressed = event->getIf<sf::Event::KeyPressed>() )
    {
      if ( keyPressed->scancode == sf::Keyboard::Scancode::P ) { toggle_pause(); }
      else if ( keyPressed->scancode == sf::Keyboard::Scancode::H ) { toggle_weapon_mod(); }
    }
    // a left click opens or closes the room door under the mouse, once per press
    else if ( const auto *mousePressed = event->getIf<sf::Event::MouseButtonPressed>() )
    {
      if ( mousePressed->button == sf::Mouse::Button::Left and not mouse_on_inventory() )
      {
        get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::TOGGLE_DOOR ) );
      }
    }
  }

  process_move_keys();

  if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::E ) )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ACTIVATE ) );
    get_systems_event_queue().trigger( Events::PlayerActionEvent( swap_inventory_action() ) );
  }
  // no swing while the click is on a door the player can open or close
  if ( not imgui_wants_mouse() and not mouse_on_inventory() and sf::Mouse::isButtonPressed( sf::Mouse::Button::Left ) and
       Sys::UniversityRoomDoorSystem::clickable_door( reg(), m_window ) == entt::null )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ATTACK ) );
  }
}

void SceneInputRouter::crypt_scene_state_handler()
{
  if ( is_paused() )
  {
    pause_overlay_input_handler();
    return;
  }
  if ( is_weapon_mod_open() )
  {
    weapon_mod_overlay_input_handler();
    return;
  }
  if ( is_tooltip_paused() )
  {
    tooltip_pause_input_handler();
    return;
  }

  using namespace sf::Keyboard;
  while ( const std::optional event = m_window.pollEvent() )
  {
    forward_to_imgui( *event );
    if ( dispatch_common_window_event( *event ) ) continue;
    if ( is_mouse_event( *event ) and imgui_wants_mouse() ) continue;
    process_inventory_slot_input( *event, /*number_keys=*/true );
    if ( process_inventory_drag( *event ) ) continue;
    if ( const auto *keyReleased = event->getIf<sf::Event::KeyReleased>() )
    {
      try_handle_debug_key( keyReleased->scancode );
      if ( keyReleased->scancode == sf::Keyboard::Scancode::Enter ) { get_systems_event_queue().trigger( Events::DismissTooltipEvent() ); }
#ifndef NDEBUG
      // debug builds only: Escape leaves the crypt straight back to the graveyard
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::Escape )
      {
        // Prevent skipping the death animation and leaving the game in a bad state
        if ( Utils::Player::get_mortality( reg() ).state != Cmp::Player::Mortality::State::ALIVE ) continue;
        enqueue( Events::SceneManagerEvent::Type::EXIT_CRYPT );
      }
#endif // NDEBUG
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::R )
      {
        get_systems_event_queue().trigger( Events::CryptRoomEvent( Events::CryptRoomEvent::Type::SHUFFLE_PASSAGES ) );
      }
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::T )
      {
        get_systems_event_queue().trigger( Events::CryptRoomEvent( Events::CryptRoomEvent::Type::FINAL_PASSAGE ) );
      }
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::Y )
      {
        get_systems_event_queue().trigger( Events::CryptRoomEvent( Events::CryptRoomEvent::Type::EXIT_ALL_PASSAGES ) );
      }
    }
    else if ( const auto *keyPressed = event->getIf<sf::Event::KeyPressed>() )
    {
      if ( keyPressed->scancode == sf::Keyboard::Scancode::P ) { toggle_pause(); }
      else if ( keyPressed->scancode == sf::Keyboard::Scancode::H ) { toggle_weapon_mod(); }
    }
  }

  process_move_keys();

  // activate the selected "requires_activation" item, e.g. the dowsing rod guide
  if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::Space ) )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ACTIVATE_ITEM ) );
  }
  if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::E ) )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ACTIVATE ) );
    get_systems_event_queue().trigger( Events::PlayerActionEvent( swap_inventory_action() ) );
  }
  if ( not imgui_wants_mouse() and not mouse_on_inventory() and sf::Mouse::isButtonPressed( sf::Mouse::Button::Left ) )
  {
    // get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::DIG ) );
    // shovel melee on NPCs with a non-zero damage_from_weapon.shovel (npc.json)
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ATTACK ) );
    // cobwebs: shovel or torch. Not DIG, which would dig through the crypt walls
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::BURN ) );
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::CUT_PLANT ) );
  }
}

void SceneInputRouter::barber_surgeon_scene_state_handler()
{
  if ( is_paused() )
  {
    pause_overlay_input_handler();
    return;
  }
  if ( is_weapon_mod_open() )
  {
    weapon_mod_overlay_input_handler();
    return;
  }
  if ( is_tooltip_paused() )
  {
    tooltip_pause_input_handler();
    return;
  }

  using namespace sf::Keyboard;
  // while the player stands at the spring/barber, the wheel picks the heal menu row and E buys it
  const bool heal_menu_open = ShopSystem::is_heal_menu_open( reg() );
  while ( const std::optional event = m_window.pollEvent() )
  {
    forward_to_imgui( *event );
    if ( dispatch_common_window_event( *event ) ) continue;
    if ( is_mouse_event( *event ) and imgui_wants_mouse() ) continue;
    if ( heal_menu_open and process_heal_menu_wheel( *event ) ) continue;
    process_inventory_slot_input( *event, /*number_keys=*/true );
    if ( process_inventory_drag( *event ) ) continue;
    if ( const auto *keyReleased = event->getIf<sf::Event::KeyReleased>() )
    {
      try_handle_debug_key( keyReleased->scancode );
      if ( keyReleased->scancode == sf::Keyboard::Scancode::Enter ) { get_systems_event_queue().trigger( Events::DismissTooltipEvent() ); }
#ifndef NDEBUG
      // debug builds only: Escape pops straight back out to the graveyard
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::Escape ) { debug_quit_scene(); }
#endif // NDEBUG
    }
    else if ( const auto *keyPressed = event->getIf<sf::Event::KeyPressed>() )
    {
      if ( keyPressed->scancode == sf::Keyboard::Scancode::P ) { toggle_pause(); }
      else if ( keyPressed->scancode == sf::Keyboard::Scancode::H ) { toggle_weapon_mod(); }
      // KeyPressed, not isKeyPressed: holding E buys only once
      else if ( heal_menu_open and keyPressed->scancode == sf::Keyboard::Scancode::E )
      {
        get_systems_event_queue().trigger( Events::OverlayEvent( Events::OverlayEvent::OverlayActions::HEAL_PURCHASE ) );
      }
    }
  }

  process_move_keys();

  if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::E ) )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ACTIVATE ) );
    // get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::DROP_CARRYITEM ) );
  }
  if ( not imgui_wants_mouse() and not mouse_on_inventory() and sf::Mouse::isButtonPressed( sf::Mouse::Button::Left ) )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ATTACK ) );
  }
}

void SceneInputRouter::shop_scene_state_handler()
{
  if ( is_paused() )
  {
    pause_overlay_input_handler();
    return;
  }
  if ( is_weapon_mod_open() )
  {
    weapon_mod_overlay_input_handler();
    return;
  }
  if ( is_yes_no_prompt_open() )
  {
    yes_no_prompt_input_handler();
    return;
  }
  m_confirm_key = ConfirmKey::UNKNOWN;
  if ( is_tooltip_paused() )
  {
    tooltip_pause_input_handler();
    return;
  }

  using namespace sf::Keyboard;
  while ( const std::optional event = m_window.pollEvent() )
  {
    forward_to_imgui( *event );
    if ( dispatch_common_window_event( *event ) ) continue;
    if ( is_mouse_event( *event ) and imgui_wants_mouse() ) continue;
    process_inventory_slot_input( *event, /*number_keys=*/false );
    if ( process_inventory_drag( *event ) ) continue;
    if ( const auto *keyReleased = event->getIf<sf::Event::KeyReleased>() )
    {
      try_handle_debug_key( keyReleased->scancode );
      if ( keyReleased->scancode == sf::Keyboard::Scancode::Enter ) { get_systems_event_queue().trigger( Events::DismissTooltipEvent() ); }
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::Escape ) { request_quit_prompt(); }
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::Num1 ) { queue_buy_item_event( 1 ); }
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::Num2 ) { queue_buy_item_event( 2 ); }
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::Num3 ) { queue_buy_item_event( 3 ); }
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::Num4 ) { queue_buy_item_event( 4 ); }
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::Num5 ) { queue_buy_item_event( 5 ); }
    }
    else if ( const auto *keyPressed = event->getIf<sf::Event::KeyPressed>() )
    {
      if ( keyPressed->scancode == sf::Keyboard::Scancode::P ) { toggle_pause(); }
      else if ( keyPressed->scancode == sf::Keyboard::Scancode::H ) { toggle_weapon_mod(); }
    }
  }

  process_move_keys();

  if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::E ) )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ACTIVATE ) );
    get_systems_event_queue().trigger( Events::PlayerActionEvent( swap_inventory_action() ) );
  }
  if ( not imgui_wants_mouse() and not mouse_on_inventory() and sf::Mouse::isButtonPressed( sf::Mouse::Button::Left ) )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ATTACK ) );
  }
}

void SceneInputRouter::ruin_scene_state_handler()
{
  if ( is_paused() )
  {
    pause_overlay_input_handler();
    return;
  }
  if ( is_weapon_mod_open() )
  {
    weapon_mod_overlay_input_handler();
    return;
  }
  if ( is_tooltip_paused() )
  {
    tooltip_pause_input_handler();
    return;
  }

  using namespace sf::Keyboard;
  while ( const std::optional event = m_window.pollEvent() )
  {
    forward_to_imgui( *event );
    if ( dispatch_common_window_event( *event ) ) continue;
    if ( is_mouse_event( *event ) and imgui_wants_mouse() ) continue;
    process_inventory_slot_input( *event, /*number_keys=*/true );
    if ( process_inventory_drag( *event ) ) continue;
    if ( const auto *keyReleased = event->getIf<sf::Event::KeyReleased>() )
    {
      try_handle_debug_key( keyReleased->scancode );
      if ( keyReleased->scancode == sf::Keyboard::Scancode::Enter ) { get_systems_event_queue().trigger( Events::DismissTooltipEvent() ); }
#ifndef NDEBUG
      // debug builds only: Escape pops straight back out to the graveyard
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::Escape ) { debug_quit_scene(); }
#endif // NDEBUG
      else if ( keyReleased->scancode == sf::Keyboard::Scancode::Space )
      {
        get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::DESELECT_POSITION ) );
      }
    }
    else if ( const auto *keyPressed = event->getIf<sf::Event::KeyPressed>() )
    {
      if ( keyPressed->scancode == sf::Keyboard::Scancode::P ) { toggle_pause(); }
      else if ( keyPressed->scancode == sf::Keyboard::Scancode::H ) { toggle_weapon_mod(); }
    }
  }

  process_move_keys();

  if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::E ) )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ACTIVATE ) );
    get_systems_event_queue().trigger( Events::PlayerActionEvent( swap_inventory_action() ) );
  }
  if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::Space ) )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::SELECT_POSITION ) );
  }
  if ( not imgui_wants_mouse() and not mouse_on_inventory() and sf::Mouse::isButtonPressed( sf::Mouse::Button::Left ) )
  {
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::ATTACK ) );
    // cobwebs: shovel or torch. Not DIG, which would dig through the puzzle blocks
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::BURN ) );
    get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::CUT_PLANT ) );
  }
}

void SceneInputRouter::game_over_scene_state_handler()
{
  using namespace sf::Keyboard;
  while ( const std::optional event = m_window.pollEvent() )
  {
    if ( dispatch_common_window_event( *event ) ) continue;
    if ( const auto *keyPressed = event->getIf<sf::Event::KeyPressed>() )
    {
      if ( keyPressed->scancode == sf::Keyboard::Scancode::R ) { enqueue( Events::SceneManagerEvent::Type::RETURN_TO_TITLE ); }
    }
  }
}

void SceneInputRouter::game_complete_scene_state_handler()
{
  while ( const std::optional event = m_window.pollEvent() )
  {
    if ( dispatch_common_window_event( *event ) ) continue;
    if ( const auto *keyPressed = event->getIf<sf::Event::KeyPressed>() )
    {
      if ( keyPressed->scancode == sf::Keyboard::Scancode::R ) { enqueue( Events::SceneManagerEvent::Type::RETURN_TO_TITLE ); }
    }
  }
}

void SceneInputRouter::level_complete_scene_state_handler()
{
  using namespace sf::Keyboard;
  while ( const std::optional event = m_window.pollEvent() )
  {
    if ( dispatch_common_window_event( *event ) ) continue;
    if ( const auto *keyPressed = event->getIf<sf::Event::KeyPressed>() )
    {
      // the continue key only works once the tally has finished (see Scene::LevelCompleteScene)
      if ( keyPressed->scancode == sf::Keyboard::Scancode::R and Utils::scene_setting<Cmp::SceneSettings::ContinueAllowed>( reg() ).value )
      {
        // the deepest level ends the run, otherwise the player restocks at the shop before the next level
        enqueue(
            Utils::Player::is_final_level_depth( reg() ) ? Events::SceneManagerEvent::Type::RETURN_TO_TITLE
                                                         : Events::SceneManagerEvent::Type::ENTER_SHOP
        );
      }
    }
  }
  // Even though there is no player movement in this scene, this function implicitly resets the Cmp::Direction.
  // This prevents bad direction data which can cause the player to wander off unexpectedly
  process_move_keys();
}

// PRIVATE

void SceneInputRouter::pause_overlay_input_handler()
{
  // gameplay is paused, so only the pause overlay's own controls get through. The grimoire and the F3 debug keys are
  // blocked: no other modal overlay or the debug panels may open while paused (see OverlayArbitrationSystem).
  while ( const std::optional event = m_window.pollEvent() )
  {
    // for the volume sliders
    forward_to_imgui( *event );
    if ( dispatch_common_window_event( *event ) ) continue;
    if ( const auto *keyPressed = event->getIf<sf::Event::KeyPressed>() )
    {
      if ( keyPressed->scancode == sf::Keyboard::Scancode::P ) { toggle_pause(); }
    }
  }
}

bool SceneInputRouter::is_paused()
{
  return Sys::OverlayArbitrationSystem::active_modal( reg() ) == Sys::OverlayArbitrationSystem::Modal::PAUSEMENU;
}

void SceneInputRouter::toggle_pause()
{
  get_systems_event_queue().trigger( Events::OverlayEvent( Events::OverlayEvent::OverlayActions::PAUSE_TOGGLE ) );
}

void SceneInputRouter::grimoire_overlay_input_handler()
{
  // gameplay is paused while the grimoire is open, so only the grimoire's own controls get through. P (pause) and the
  // F3 debug keys are blocked too: no other modal overlay or the debug panels may open while the grimoire is open
  // (see OverlayArbitrationSystem).
  while ( const std::optional event = m_window.pollEvent() )
  {
    // for the tab bar
    forward_to_imgui( *event );
    if ( dispatch_common_window_event( *event ) ) continue;
    process_grimoire_wheel( *event );
  }
  process_grimoire_keys();
}

void SceneInputRouter::weapon_mod_overlay_input_handler()
{
  // gameplay is paused while the weapon-mod overlay is open, so only H (close) and item drags between the inventory, the
  // overlay's sockets and the world get through. P (pause), the grimoire and
  // the F3 debug keys are blocked: no other modal overlay or the debug panels may open while it is open (see
  // OverlayArbitrationSystem).
  while ( const std::optional event = m_window.pollEvent() )
  {
    forward_to_imgui( *event );
    if ( dispatch_common_window_event( *event ) ) continue;
    process_weapon_mod_drag( *event );
    if ( const auto *keyPressed = event->getIf<sf::Event::KeyPressed>() )
    {
      if ( keyPressed->scancode == sf::Keyboard::Scancode::H ) { toggle_weapon_mod(); }
    }
  }
}

bool SceneInputRouter::is_weapon_mod_open()
{
  return Sys::OverlayArbitrationSystem::active_modal( reg() ) == Sys::OverlayArbitrationSystem::Modal::WEAPON_MOD;
}

void SceneInputRouter::toggle_weapon_mod()
{
  get_systems_event_queue().trigger( Events::OverlayEvent( Events::OverlayEvent::OverlayActions::WEAPON_MOD_TOGGLE ) );
}

void SceneInputRouter::tooltip_pause_input_handler()
{
  // gameplay is paused while a pausing tooltip is shown, so only Enter (dismiss) gets through. P (pause), the grimoire
  // and the F3 debug keys are blocked: no modal overlay or the debug panels may open during a tooltip pause (see
  // OverlayArbitrationSystem).
  while ( const std::optional event = m_window.pollEvent() )
  {
    forward_to_imgui( *event );
    if ( dispatch_common_window_event( *event ) ) continue;
    if ( const auto *keyReleased = event->getIf<sf::Event::KeyReleased>() )
    {
      if ( keyReleased->scancode == sf::Keyboard::Scancode::Enter ) { get_systems_event_queue().trigger( Events::DismissTooltipEvent() ); }
    }
  }
}

void SceneInputRouter::yes_no_prompt_input_handler()
{
  // gameplay is paused while a prompt is open, so only its own controls get through. P (pause), the grimoire and the
  // F3 debug keys are blocked (see OverlayArbitrationSystem).
  using Action = Events::OverlayEvent::OverlayActions;
  auto trigger = []( Action action ) { get_systems_event_queue().trigger( Events::OverlayEvent( action ) ); };
  // first frame open: is an E (e.g. the one that opened the leave prompt) still held? (its release may already have been consumed)
  if ( m_confirm_key == ConfirmKey::UNKNOWN )
  {
    m_confirm_key = sf::Keyboard::isKeyPressed( sf::Keyboard::Scancode::E ) ? ConfirmKey::HELD_FROM_OPEN : ConfirmKey::READY;
  }
  while ( const std::optional event = m_window.pollEvent() )
  {
    forward_to_imgui( *event );
    if ( dispatch_common_window_event( *event ) ) continue;
    if ( const auto *keyPressed = event->getIf<sf::Event::KeyPressed>() )
    {
      const auto scancode = keyPressed->scancode;
      if ( scancode == sf::Keyboard::Scancode::Up or scancode == sf::Keyboard::Scancode::W ) { trigger( Action::PROMPT_PREV ); }
      else if ( scancode == sf::Keyboard::Scancode::Down or scancode == sf::Keyboard::Scancode::S ) { trigger( Action::PROMPT_NEXT ); }
      // key-repeats of the E that opened the prompt are ignored, see ConfirmKey
      else if ( scancode == sf::Keyboard::Scancode::E and m_confirm_key == ConfirmKey::READY ) { m_confirm_key = ConfirmKey::ARMED; }
    }
    // answer on release: the gameplay handler must never see a stray Escape release (it opens the quit prompt), and a held E
    // (which opened the prompt, and key-repeats) is never an answer: E only confirms once pressed afresh
    else if ( const auto *keyReleased = event->getIf<sf::Event::KeyReleased>() )
    {
      const auto scancode = keyReleased->scancode;
      if ( scancode == sf::Keyboard::Scancode::E )
      {
        if ( m_confirm_key == ConfirmKey::ARMED ) { trigger( Action::PROMPT_CONFIRM ); }
        m_confirm_key = ConfirmKey::READY;
      }
      else if ( scancode == sf::Keyboard::Scancode::Y ) { trigger( Action::PROMPT_YES ); }
      else if ( scancode == sf::Keyboard::Scancode::N or scancode == sf::Keyboard::Scancode::Escape ) { trigger( Action::PROMPT_NO ); }
    }
    else if ( const auto *wheelScrolled = event->getIf<sf::Event::MouseWheelScrolled>() )
    {
      // scroll up/away for the previous row, down/towards for the next, like the inventory slots
      if ( wheelScrolled->wheel == sf::Mouse::Wheel::Vertical and wheelScrolled->delta != 0.f )
      {
        trigger( wheelScrolled->delta > 0.f ? Action::PROMPT_PREV : Action::PROMPT_NEXT );
      }
    }
  }
}

bool SceneInputRouter::is_yes_no_prompt_open()
{
  const auto modal = Sys::OverlayArbitrationSystem::active_modal( reg() );
  return modal == Sys::OverlayArbitrationSystem::Modal::COMPLETE_GRAVEYARD_PROMPT or modal == Sys::OverlayArbitrationSystem::Modal::QUIT_GAME_PROMPT;
}

bool SceneInputRouter::is_tooltip_paused()
{
  return Sys::OverlayArbitrationSystem::active_modal( reg() ) == Sys::OverlayArbitrationSystem::Modal::TOOLTIP;
}

bool SceneInputRouter::is_grimoire_open()
{
  return Sys::OverlayArbitrationSystem::active_modal( reg() ) == Sys::OverlayArbitrationSystem::Modal::GRIMOIRE;
}

void SceneInputRouter::process_grimoire_keys()
{
  if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::G ) )
  {
    get_systems_event_queue().trigger( Events::OverlayEvent( Events::OverlayEvent::OverlayActions::GRIMOIRE_TOGGLE ) );
  }
  if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::Left ) )
  {
    get_systems_event_queue().trigger( Events::OverlayEvent( Events::OverlayEvent::OverlayActions::GRIMOIRE_PREV ) );
  }
  if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::Right ) )
  {
    get_systems_event_queue().trigger( Events::OverlayEvent( Events::OverlayEvent::OverlayActions::GRIMOIRE_NEXT ) );
  }
}

void SceneInputRouter::process_grimoire_wheel( const sf::Event &event )
{
  const auto *wheelScrolled = event.getIf<sf::Event::MouseWheelScrolled>();
  // scroll up/away for the previous grimoire page, down/towards for the next, like scrolling a document
  if ( wheelScrolled and wheelScrolled->wheel == sf::Mouse::Wheel::Vertical and wheelScrolled->delta != 0.f )
  {
    const auto action = wheelScrolled->delta > 0.f ? Events::OverlayEvent::OverlayActions::GRIMOIRE_NEXT
                                                   : Events::OverlayEvent::OverlayActions::GRIMOIRE_PREV;
    get_systems_event_queue().trigger( Events::OverlayEvent( action ) );
  }
}

bool SceneInputRouter::process_heal_menu_wheel( const sf::Event &event )
{
  const auto *wheelScrolled = event.getIf<sf::Event::MouseWheelScrolled>();
  if ( not wheelScrolled or wheelScrolled->wheel != sf::Mouse::Wheel::Vertical ) return false;
  // swallow the wheel either way, so it never changes the inventory slot while the heal menu is open
  if ( wheelScrolled->delta == 0.f ) return true;
  // scroll up/away for the previous row, down/towards for the next, like the inventory slots
  const auto action = wheelScrolled->delta > 0.f ? Events::OverlayEvent::OverlayActions::HEAL_PREV : Events::OverlayEvent::OverlayActions::HEAL_NEXT;
  get_systems_event_queue().trigger( Events::OverlayEvent( action ) );
  return true;
}

void SceneInputRouter::process_inventory_slot_input( const sf::Event &event, bool number_keys )
{
  using Mode = Events::SelectInventorySlotEvent::Mode;
  if ( const auto *wheelScrolled = event.getIf<sf::Event::MouseWheelScrolled>() )
  {
    // scroll up/away for the previous slot, down/towards for the next
    if ( wheelScrolled->wheel != sf::Mouse::Wheel::Vertical or wheelScrolled->delta == 0.f ) return;
    get_systems_event_queue().trigger( Events::SelectInventorySlotEvent( wheelScrolled->delta > 0.f ? Mode::PREV : Mode::NEXT ) );
    return;
  }
  if ( not number_keys ) return;
  if ( const auto *keyPressed = event.getIf<sf::Event::KeyPressed>() )
  {
    // the number row only: scancodes never match the numpad keys, which are debug keys
    using sf::Keyboard::Scancode;
    static constexpr std::array<Scancode, Cmp::kMaxInventorySlots>
        kSlotKeys{ Scancode::Num1, Scancode::Num2, Scancode::Num3, Scancode::Num4, Scancode::Num5 };
    const auto it = std::ranges::find( kSlotKeys, keyPressed->scancode );
    if ( it == kSlotKeys.end() ) return;
    const auto idx = static_cast<uint8_t>( std::distance( kSlotKeys.begin(), it ) );
    get_systems_event_queue().trigger( Events::SelectInventorySlotEvent( Mode::INDEX, idx ) );
  }
}

entt::entity SceneInputRouter::find_player()
{
  auto player_view = reg().view<Cmp::Player::Character>();
  return player_view.empty() ? entt::null : player_view.front();
}

bool SceneInputRouter::begin_inventory_drag( sf::Vector2f pos )
{
  // every press starts afresh, so a release missed while a menu was open can't leave a drag stuck on
  reg().clear<Cmp::InventoryDrag, Cmp::Player::WeaponModDrag>();
  const auto idx = Utils::Player::inventory_slot_at( reg(), pos );
  if ( not idx ) return false;
  const auto player_entt = find_player();
  const auto slot_entt = Utils::Player::get_inventory_slot_entt( reg(), *idx );
  if ( player_entt != entt::null and slot_entt != entt::null and not reg().get<Cmp::PlayerInventorySlot>( slot_entt ).empty() )
  {
    reg().emplace<Cmp::InventoryDrag>( player_entt, *idx );
  }
  // a click on the inventory is never a bow draw, even on an empty slot
  return true;
}

std::optional<uint8_t> SceneInputRouter::take_inventory_drag()
{
  auto drag_view = reg().view<Cmp::InventoryDrag>();
  if ( drag_view.empty() ) return std::nullopt;
  const uint8_t from = drag_view.get<Cmp::InventoryDrag>( drag_view.front() ).m_from_slot;
  reg().clear<Cmp::InventoryDrag>();
  return from;
}

std::optional<Cmp::Player::WeaponModSlot::Part> SceneInputRouter::take_weapon_mod_drag()
{
  auto drag_view = reg().view<Cmp::Player::WeaponModDrag>();
  if ( drag_view.empty() ) return std::nullopt;
  const auto from = drag_view.get<Cmp::Player::WeaponModDrag>( drag_view.front() ).m_from_part;
  reg().clear<Cmp::Player::WeaponModDrag>();
  return from;
}

entt::entity SceneInputRouter::weapon_mod_slot_at( sf::Vector2f pos )
{
  for ( auto [slot_entt, slot_cmp] : reg().view<Cmp::Player::WeaponModSlot>().each() )
  {
    if ( slot_cmp.m_screen_rect and slot_cmp.m_screen_rect->contains( pos ) ) return slot_entt;
  }
  return entt::null;
}

bool SceneInputRouter::process_inventory_drag( const sf::Event &event )
{
  if ( const auto *pressed = event.getIf<sf::Event::MouseButtonPressed>(); pressed and pressed->button == sf::Mouse::Button::Left )
  {
    return begin_inventory_drag( sf::Vector2f( pressed->position ) );
  }
  if ( const auto *released = event.getIf<sf::Event::MouseButtonReleased>(); released and released->button == sf::Mouse::Button::Left )
  {
    const auto from = take_inventory_drag();
    if ( not from ) return false; // not a drag, e.g. releasing a bow drawn in the world
    // dropped on another slot it moves there, off the inventory it drops into the world (if there is room, see
    // Cmp::InventoryDrag::m_world_drop_blocked), and back on its own slot the drag is cancelled
    const auto to = Utils::Player::inventory_slot_at( reg(), sf::Vector2f( released->position ) );
    if ( not to ) { get_systems_event_queue().trigger( Events::DropInventorySlotEvent( *from ) ); }
    else if ( *to != *from ) { get_systems_event_queue().trigger( Events::MoveInventorySlotEvent( *from, *to ) ); }
    return true;
  }
  if ( event.is<sf::Event::FocusLost>() ) { reg().clear<Cmp::InventoryDrag>(); }
  return false;
}

void SceneInputRouter::process_weapon_mod_drag( const sf::Event &event )
{
  auto mods_view = reg().view<Cmp::Player::WeaponMods>();
  if ( mods_view.empty() ) return;
  const auto player_entt = mods_view.front();
  const auto &mods_cmp = mods_view.get<Cmp::Player::WeaponMods>( player_entt );

  if ( const auto *pressed = event.getIf<sf::Event::MouseButtonPressed>(); pressed and pressed->button == sf::Mouse::Button::Left )
  {
    const sf::Vector2f pos( pressed->position );
    if ( begin_inventory_drag( pos ) ) return;
    // only a socket with a mod in it can be dragged from
    if ( const auto slot_entt = weapon_mod_slot_at( pos ); slot_entt != entt::null )
    {
      const auto &slot_cmp = reg().get<Cmp::Player::WeaponModSlot>( slot_entt );
      if ( not slot_cmp.empty() ) { reg().emplace<Cmp::Player::WeaponModDrag>( player_entt, slot_cmp.m_part ); }
    }
    return;
  }
  if ( const auto *released = event.getIf<sf::Event::MouseButtonReleased>(); released and released->button == sf::Mouse::Button::Left )
  {
    const sf::Vector2f pos( released->position );
    const auto to_slot = Utils::Player::inventory_slot_at( reg(), pos );
    // off the panel (and the inventory) it drops into the world; on the panel but not a socket the drag is cancelled
    const bool into_world = not to_slot and not mods_cmp.over_panel( pos );
    if ( const auto from_slot = take_inventory_drag() )
    {
      if ( const auto to_socket = weapon_mod_slot_at( pos ); to_socket != entt::null )
      {
        get_systems_event_queue().trigger( Events::ExchangeWeaponModEvent( *from_slot, reg().get<Cmp::Player::WeaponModSlot>( to_socket ).m_part ) );
      }
      else if ( to_slot and *to_slot != *from_slot ) { get_systems_event_queue().trigger( Events::MoveInventorySlotEvent( *from_slot, *to_slot ) ); }
      else if ( into_world ) { get_systems_event_queue().trigger( Events::DropInventorySlotEvent( *from_slot ) ); }
    }
    else if ( const auto from_part = take_weapon_mod_drag() )
    {
      if ( to_slot ) { get_systems_event_queue().trigger( Events::ExchangeWeaponModEvent( *to_slot, *from_part ) ); }
      else if ( into_world ) { get_systems_event_queue().trigger( Events::DropWeaponModEvent( *from_part ) ); }
    }
    return;
  }
  if ( event.is<sf::Event::FocusLost>() ) { reg().clear<Cmp::InventoryDrag, Cmp::Player::WeaponModDrag>(); }
}

bool SceneInputRouter::mouse_on_inventory()
{
  if ( not reg().view<Cmp::InventoryDrag>().empty() ) return true;
  return Utils::Player::inventory_slot_at( reg(), sf::Vector2f( sf::Mouse::getPosition( m_window ) ) ).has_value();
}

Events::PlayerActionEvent::GameActions SceneInputRouter::swap_inventory_action()
{
  using GameActions = Events::PlayerActionEvent::GameActions;
  const bool shift = sf::Keyboard::isKeyPressed( sf::Keyboard::Key::LShift ) or sf::Keyboard::isKeyPressed( sf::Keyboard::Key::RShift );
  return shift ? GameActions::SWAP_INVENTORY_ALL : GameActions::SWAP_INVENTORY;
}

void SceneInputRouter::process_move_keys()
{
  // allow multiple changes to the direction vector, otherwise we get a delayed slurred movement
  auto player_direction_view = reg().view<Cmp::Player::Character, Cmp::Direction>();
  for ( auto [entity, player, direction] : player_direction_view.each() )
  {
    direction.x = 0;
    direction.y = 0;
    if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::W ) ) { direction.y = -1.0f; } // move player up
    if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::A ) ) { direction.x = -1.0f; } // move player left
    if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::D ) ) { direction.x = 1.0f; }  // move player right
    if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::S ) ) { direction.y = 1.0f; }  // move player down
  }
}

void SceneInputRouter::forward_to_imgui( const sf::Event &event )
{
  // OverlayArbitrationSystem pumps an ImGui frame every gameplay frame, so forwarded events never pile up in ImGui's
  // queue (see comment in settings_scene_state_handler).
  ImGui::SFML::ProcessEvent( m_window, event );
}

bool SceneInputRouter::imgui_wants_mouse()
{
  // WantCaptureMouse is left over from the last ImGui frame, i.e. whether the mouse is over (or dragging) an overlay
  // window that takes input, such as the F3 debug panels. The grimoire hover overlay never takes input.
  return ImGui::GetIO().WantCaptureMouse;
}

bool SceneInputRouter::is_mouse_event( const sf::Event &event )
{
  return event.is<sf::Event::MouseButtonPressed>() or event.is<sf::Event::MouseButtonReleased>() or event.is<sf::Event::MouseWheelScrolled>();
}

bool SceneInputRouter::dispatch_common_window_event( const sf::Event &event )
{
  if ( event.is<sf::Event::Closed>() )
  {
    m_window.close();
    return true;
  }
  if ( const auto *resized = event.getIf<sf::Event::Resized>() )
  {
    resize_window( resized->size );
    return true;
  }
  return false;
}

template <typename SettingComponent>
void SceneInputRouter::toggle_setting( std::string_view log_prefix )
{
  bool &current_setting = Utils::scene_setting<SettingComponent>( reg() ).enabled;
  current_setting = not current_setting;
  SPDLOG_INFO( "{} now {}", log_prefix, current_setting ? "ENABLED" : "DISABLED" );
}

void SceneInputRouter::try_handle_debug_key( [[maybe_unused]] sf::Keyboard::Scancode scancode )
{
#ifndef NDEBUG
  using namespace sf::Keyboard;
  if ( scancode == Scancode::F1 ) { toggle_setting<Cmp::SceneSettings::CollisionDetection>( "Collisions are" ); }
  else if ( scancode == Scancode::F2 ) { toggle_setting<Cmp::SceneSettings::ShowPathFinding>( "Show pathfinding is" ); }
  else if ( scancode == Scancode::F3 )
  {
    get_systems_event_queue().trigger( Events::OverlayEvent( Events::OverlayEvent::OverlayActions::DEBUG_TOGGLE ) );
  }
  else if ( scancode == Scancode::F4 ) { toggle_setting<Cmp::SceneSettings::ShowNavmesh>( "Show navmesh is" ); }
  else if ( scancode == Scancode::F9 and Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::GRAVEYARD ) )
  {
    // jump to the final level: VillageScene::on_init() adds one level, landing the player on exactly MaxLevelDepth
    const auto max_depth = static_cast<unsigned int>( std::max( 1, Sys::PersistSystem::get<Cmp::Persist::MaxLevelDepth>( reg() ).get_value() ) );
    auto &level_depth = Utils::Player::get_level_depth( reg() );
    if ( level_depth.get_count() + 1 < max_depth ) { level_depth.increment_count( max_depth - 1 - level_depth.get_count() ); }
    Factory::Player::remove_player_last_graveyard_pos( reg() );
    enqueue( Events::SceneManagerEvent::Type::ENTER_VILLAGE );
  }
  else if ( scancode == Scancode::F10 and Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::GRAVEYARD ) )
  {
    Factory::Player::remove_player_last_graveyard_pos( reg() );
    enqueue( Events::SceneManagerEvent::Type::ENTER_UNIVERSITY );
  }
  else if ( scancode == Scancode::F11 ) { toggle_setting<Cmp::SceneSettings::FullMapView>( "Full map view is" ); }
  else if ( scancode == Scancode::Numpad3 ) { Utils::Player::get_stats( reg() ).apply( { {}, {}, {}, Cmp::Stats::Infamy{ 10 }, {}, {} } ); }
  else if ( scancode == Scancode::Numpad2 ) { Utils::Player::get_stats( reg() ).apply( { {}, {}, Cmp::Stats::Despair{ 10 }, {}, {}, {} } ); }
  else if ( scancode == Scancode::NumpadEnter ) { Utils::Player::get_stats( reg() ).apply( { Cmp::Stats::Health{ 10 }, {}, {}, {}, {}, {} } ); }
  else if ( scancode == Scancode::NumpadMinus ) { Utils::Player::get_stats( reg() ).decay_all_toxidrome( 10 ); }
  else if ( scancode == Scancode::NumpadPlus )
  {
    auto brady = Factory::Toxicity::create_toxidrome( "bradycardia", 10 );
    Utils::Player::get_stats( reg() ).apply( { {}, {}, {}, {}, {}, {}, brady } );
    auto venom = Factory::Toxicity::create_toxidrome( "venom", 10 );
    Utils::Player::get_stats( reg() ).apply( { {}, {}, {}, {}, {}, {}, venom } );
    auto photo = Factory::Toxicity::create_toxidrome( "phototoxia", 10 );
    Utils::Player::get_stats( reg() ).apply( { {}, {}, {}, {}, {}, {}, photo } );
    auto hallucin = Factory::Toxicity::create_toxidrome( "halucinogen", 10 );
    Utils::Player::get_stats( reg() ).apply( { {}, {}, {}, {}, {}, {}, hallucin } );
    auto hypoxia = Factory::Toxicity::create_toxidrome( "hypoxia", 10 );
    Utils::Player::get_stats( reg() ).apply( { {}, {}, {}, {}, {}, {}, hypoxia } );
    auto vertigo = Factory::Toxicity::create_toxidrome( "vertigo", 10 );
    Utils::Player::get_stats( reg() ).apply( { {}, {}, {}, {}, {}, {}, vertigo } );
  }
  else if ( scancode == Scancode::NumpadMultiply ) { Utils::Player::get_wealth( reg() ).wealth += 1; }
  else if ( scancode == Scancode::NumpadDivide )
  {
    // fill one random empty part slot in the first barrel that isn't full
    for ( auto [barrel_entt, barrel_cmp] : reg().view<Cmp::Cart::Barrel>().each() )
    {
      if ( barrel_cmp.is_full() ) continue;
      std::vector<std::string_view> empty_parts;
      for ( const auto &[name, filled] : barrel_cmp )
      {
        if ( not filled ) empty_parts.push_back( name );
      }
      barrel_cmp.fill( Sys::SpriteKey( empty_parts.at( Cmp::RandomInt( 0, static_cast<int>( empty_parts.size() ) - 1 ).gen() ) ) );
      break;
    }
  }
  else if ( scancode == Scancode::Numpad7 ) { Utils::Player::get_stats( reg() ).apply( { {}, {}, {}, {}, Cmp::Stats::Luck{ 10 }, {} } ); }
  else if ( scancode == Scancode::Numpad4 ) { Utils::Player::get_stats( reg() ).apply( { {}, {}, {}, {}, Cmp::Stats::Luck{ -10 }, {} } ); }
  else if ( scancode == Scancode::Numpad9 ) { Utils::Player::get_stats( reg() ).apply( { {}, Cmp::Stats::Fear{ 10 }, {}, {}, {}, {} } ); }
  else if ( scancode == Scancode::Numpad6 ) { Utils::Player::get_stats( reg() ).apply( { {}, Cmp::Stats::Fear{ -10 }, {}, {}, {}, {} } ); }
  else if ( scancode == Scancode::F5 )
  {
    Factory::Player::add_player_last_graveyard_pos( reg(), Utils::Player::get_position( reg() ), { 0.f, 0.f } );
    enqueue( Events::SceneManagerEvent::Type::ENTER_CRYPT );
  }
  else if ( scancode == Scancode::F6 )
  {
    Factory::Player::add_player_last_graveyard_pos( reg(), Utils::Player::get_position( reg() ), { 0.f, 0.f } );
    enqueue( Events::SceneManagerEvent::Type::ENTER_BARBERSURGEON );
  }
  else if ( scancode == Scancode::F7 )
  {
    Factory::Player::add_player_last_graveyard_pos( reg(), Utils::Player::get_position( reg() ), { 0.f, 0.f } );
    enqueue( Events::SceneManagerEvent::Type::ENTER_RUIN_LOWER );
  }
  else if ( scancode == Scancode::F8 )
  {
    enqueue( Events::SceneManagerEvent::Type::LEVEL_COMPLETE );
    Factory::Player::remove_player_last_graveyard_pos( reg() );
  }
#endif // NDEBUG
}

void SceneInputRouter::resize_window( sf::Vector2u size )
{
  sf::FloatRect visibleArea( { 0.f, 0.f }, sf::Vector2f( size ) );
  m_window.setView( sf::View( visibleArea ) );
}

void SceneInputRouter::queue_buy_item_event( uint8_t item_idx )
{
  get_systems_event_queue().enqueue( Events::BuyShopItemEvent( item_idx ) );
}

void SceneInputRouter::request_quit_prompt()
{
  // Prevent skipping the death animation and leaving the game in a bad state
  if ( Utils::Player::get_mortality( reg() ).state != Cmp::Player::Mortality::State::ALIVE ) return;
  get_systems_event_queue().trigger( Events::OverlayEvent( Events::OverlayEvent::OverlayActions::QUIT_GAME_PROMPT_OPEN ) );
}

#ifndef NDEBUG
void SceneInputRouter::debug_quit_scene()
{
  // Prevent skipping the death animation and leaving the game in a bad state
  if ( Utils::Player::get_mortality( reg() ).state != Cmp::Player::Mortality::State::ALIVE ) return;
  m_sound_bank.stop_all();
  enqueue( Events::SceneManagerEvent::Type::QUIT_GAME );
}
#endif // NDEBUG

void SceneInputRouter::enqueue( Events::SceneManagerEvent::Type type )
{
  m_scenemanager_event_dispatcher.enqueue( Events::SceneManagerEvent( type ) );
}

void SceneInputRouter::toggle_particle_test( bool enable )
{
  for ( auto [entt, owner] : reg().view<Cmp::Particle::SpriteOwner>().each() )
  {
    if ( enable )
    {
      owner.sprite->restart();
      SPDLOG_INFO( "Particle sprite {} is now ENABLED", owner.sprite->get_tag() );
    }
    else
    {
      owner.sprite->stop();
      SPDLOG_INFO( "Particle sprite {} is now DISABLED", owner.sprite->get_tag() );
    }
  }
}

} // namespace Game::Sys