#include <Audio/SoundBank.hpp>
#include <Components/Cart/Barrel.hpp>
#include <Components/Cart/BarrelOverlayOpen.hpp>
#include <Components/Cart/MultiBlock.hpp>
#include <Components/Horse/MultiBlock.hpp>
#include <Components/Inventory/PlayerInventorySlot.hpp>
#include <Components/SceneSettings/CurrentScene.hpp>
#include <Events/LeaveRefusedEvent.hpp>
#include <Events/OverlayEvent.hpp>
#include <Factory/PlayerFactory.hpp>
#include <SceneControl/Events/SceneManagerEvent.hpp>
#include <Systems/CartHorseSystem.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <algorithm>

namespace Game::Sys
{

CartHorseSystem::CartHorseSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank,
                                  entt::dispatcher &scenemanager_event_dispatcher )
    : BaseSystem( reg, window, sound_bank ),
      m_scenemanager_event_dispatcher( scenemanager_event_dispatcher )
{
  SPDLOG_DEBUG( "CartHorseSystem initialized" );
  std::ignore = get_systems_event_queue().sink<Events::PlayerActionEvent>().connect<&CartHorseSystem::on_player_action>( this );
  std::ignore = get_systems_event_queue().sink<Events::LeaveLevelEvent>().connect<&CartHorseSystem::on_leave_level>( this );
}

void CartHorseSystem::update( sf::Time dt )
{
  m_since_horse_activated = std::min( m_since_horse_activated + dt, kHorseCooldown );
  // a frame without ACTIVATE means E was released: the next ACTIVATE is a new press
  if ( not m_activate_seen ) { m_activate_held = false; }
  m_activate_seen = false;

  for ( auto [cart_entt, cart_cmp] : reg().view<Cmp::Cart::MultiBlock>().each() )
  {
    const bool facing = Utils::Player::is_player_facing( reg(), cart_cmp );
    const bool open = reg().all_of<Cmp::Cart::BarrelOverlayOpen>( cart_entt );
    if ( facing and not open ) { reg().emplace<Cmp::Cart::BarrelOverlayOpen>( cart_entt ); }
    else if ( not facing and open ) { reg().remove<Cmp::Cart::BarrelOverlayOpen>( cart_entt ); }
  }
}

void CartHorseSystem::on_player_action( Events::PlayerActionEvent ev )
{
  if ( ev.action != Events::PlayerActionEvent::GameActions::ACTIVATE ) { return; }
  // the cart and leave prompt belong to the graveyard: the village horse is Sys::VillageHorseSystem's
  if ( not Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::GRAVEYARD ) ) { return; }
  // one action per key press, not per frame the key is held
  m_activate_seen = true;
  if ( m_activate_held ) { return; }
  m_activate_held = true;

  if ( try_activate_horse() ) { return; }
  try_load_cart();
}

void CartHorseSystem::on_leave_level( [[maybe_unused]] const Events::LeaveLevelEvent &ev )
{
  SPDLOG_INFO( "Player left the graveyard by the horse" );
  m_scenemanager_event_dispatcher.enqueue<Events::SceneManagerEvent>( Events::SceneManagerEvent::Type::LEVEL_COMPLETE );
  Factory::Player::remove_player_last_graveyard_pos( reg() );
}

bool CartHorseSystem::try_activate_horse()
{
  for ( auto [horse_entt, horse_cmp] : reg().view<Cmp::Horse::MultiBlock>().each() )
  {
    if ( not Utils::Player::is_player_facing( reg(), horse_cmp ) ) { continue; }

    // no scene transitions mid-flight - the player must land first
    if ( Utils::Player::is_flying( reg() ) or m_since_horse_activated < kHorseCooldown ) { return true; }
    m_since_horse_activated = sf::Time::Zero;

    auto &neigh = m_sound_bank.get_effect( "horse_neigh" );
    if ( neigh.getStatus() != sf::Sound::Status::Playing ) { neigh.play(); }

    // nothing to take away: the player must put at least one cadaver part in the cart first
    if ( all_barrels_empty() ) { get_systems_event_queue().trigger( Events::LeaveRefusedEvent{ horse_cmp } ); }
    // OverlayArbitrationSystem decides whether the prompt may open
    else { get_systems_event_queue().trigger( Events::OverlayEvent( Events::OverlayEvent::OverlayActions::COMPLETE_GRAVEYARD_PROMPT_OPEN ) ); }
    return true;
  }
  return false;
}

void CartHorseSystem::try_load_cart()
{
  for ( auto [cart_entt, cart_cmp] : reg().view<Cmp::Cart::MultiBlock>().each() )
  {
    if ( not Utils::Player::is_player_facing( reg(), cart_cmp ) ) { continue; }
    transfer_selected_item();
    return;
  }
}

bool CartHorseSystem::all_barrels_empty() const
{
  for ( auto [barrel_entt, barrel_cmp] : reg().view<const Cmp::Cart::Barrel>().each() )
  {
    if ( barrel_cmp.filled_count() > 0 ) { return false; }
  }
  return true;
}

void CartHorseSystem::transfer_selected_item()
{
  if ( Utils::Player::is_player_eating( reg() ) ) { return; }

  const auto slot_entt = Utils::Player::get_selected_slot_entt( reg() );
  if ( slot_entt == entt::null ) { return; }
  const auto &slot_cmp = reg().get<Cmp::PlayerInventorySlot>( slot_entt );
  if ( slot_cmp.empty() ) { return; }

  // a copy: taking the last item empties the slot
  const Sys::SpriteKey item_sprite = slot_cmp.m_item->sprite_type;
  if ( not Cmp::Cart::Barrel::is_part( item_sprite ) ) { return; }

  // the first barrel in view order without this part, see the class comment
  for ( auto [barrel_entt, barrel_cmp] : reg().view<Cmp::Cart::Barrel>().each() )
  {
    if ( barrel_cmp.has( item_sprite ) ) { continue; }

    barrel_cmp.fill( item_sprite );
    Factory::Player::take_one_from_slot( reg(), slot_entt );
    m_sound_bank.get_effect( "drop_inventory" ).play();
    return;
  }
}

} // namespace Game::Sys
