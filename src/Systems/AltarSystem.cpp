#include <Audio/SoundBank.hpp>
#include <Components/Altar/AltarActivationTimer.hpp>
#include <Components/Altar/MultiBlock.hpp>
#include <Components/Altar/Offering.hpp>
#include <Components/Altar/Segment.hpp>
#include <Components/AnimData.hpp>
#include <Components/Inventory/FlashUIExtraLife.hpp>
#include <Components/Inventory/FlashUIWealth.hpp>
#include <Components/Npc/SummonOffering.hpp>
#include <Components/Persistent/AltarOfferingCooldown.hpp>
#include <Components/Persistent/AltarSummonOfferingCooldown.hpp>
#include <Components/Player/ExtraLife.hpp>
#include <Components/Player/ToxicImmunity.hpp>
#include <Components/Player/Wealth.hpp>
#include <Components/SceneSettings/CurrentScene.hpp>
#include <Components/Stats/ActionReward.hpp>
#include <Components/Stats/BaseAction.hpp>
#include <Components/Stats/OfferingAction.hpp>
#include <Components/Stats/PlayerStats.hpp>
#include <Components/Stats/SideEffects.hpp>
#include <Components/UUID.hpp>
#include <Events/CreateItemEvent.hpp>
#include <Events/PlayerActionEvent.hpp>
#include <Factory/AltarFactory.hpp>
#include <Factory/ParticleFactory.hpp>
#include <Factory/PlayerFactory.hpp>
#include <SFML/System/Time.hpp>
#include <Systems/AltarSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Stores/ItemStore.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Systems/Stores/StoreKey.hpp>
#include <Utils/Npc.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <stdexcept>

namespace Game::Sys
{

AltarSystem::AltarSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseSystem( reg, window, sound_bank )
{
  std::ignore = get_systems_event_queue().sink<Events::PlayerActionEvent>().connect<&AltarSystem::on_player_action>( this );
}

void AltarSystem::on_player_action( Events::PlayerActionEvent ev )
{
  if ( ev.action != Events::PlayerActionEvent::GameActions::ACTIVATE ) return;

  for ( auto [altar_entity, altar_cmp] : reg().view<Cmp::Altar::MultiBlock>().each() )
  {
    if ( not Utils::Player::is_player_near( reg(), altar_cmp ) ) continue;

    SPDLOG_DEBUG( "Player collided with Altar at ({}, {})", altar_cmp.position.x, altar_cmp.position.y );
    check_player_altar_offering( altar_entity, altar_cmp );
  }
}

void AltarSystem::update( sf::Time dt )
{
  if ( Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::GRAVEYARD ) )
  {
    update_mb_zorder<Cmp::Altar::MultiBlock, Cmp::Altar::Segment>();
    if ( auto *altar_timer = reg().try_get<Cmp::Altar::ActivationTimer>( Utils::Player::get_entity( reg() ) ) ) *altar_timer += dt;
    // tidy up any dead altar offering animations
    auto altar_offering_view = reg().view<Cmp::Altar::Offering, Cmp::AnimData>();
    for ( auto [altar_offering_entt, altar_offering_cmp, altar_offering_anim_cmp] : altar_offering_view.each() )
    {
      if ( not altar_offering_anim_cmp.m_enabled )
      {
        if ( reg().valid( altar_offering_entt ) ) { reg().destroy( altar_offering_entt ); }
      }
    }
  }
}

bool AltarSystem::check_player_altar_offering( entt::entity altar_entity, Cmp::Altar::MultiBlock &altar_cmp )
{
  auto *altar_timer = reg().try_get<Cmp::Altar::ActivationTimer>( Utils::Player::get_entity( reg() ) );
  if ( altar_timer )
  {
    // summoning offerings (e.g. Azazel's jewelry) come in batches, so they can be offered in quicker succession
    const auto inventory_entt = Utils::Player::get_inventory_entt( reg() );
    const bool is_summon_offering = reg().valid( inventory_entt ) and reg().all_of<Cmp::Npc::SummonOffering>( inventory_entt );
    const sf::Time timeout = is_summon_offering
                                 ? sf::seconds( Sys::PersistSystem::get<Cmp::Persist::AltarSummonOfferingCooldown>( reg() ).get_value() )
                                 : sf::seconds( Sys::PersistSystem::get<Cmp::Persist::AltarOfferingCooldown>( reg() ).get_value() );
    if ( *altar_timer < timeout ) return false;
  }

  auto *altar_uuid_cmp = reg().try_get<Cmp::UUID>( altar_entity );
  if ( not altar_uuid_cmp ) throw std::runtime_error( "Altar does not have UUID" );

  return try_offer_held_item( altar_entity, altar_cmp, *altar_uuid_cmp );
}

bool AltarSystem::try_offer_held_item( entt::entity altar_entity, Cmp::Altar::MultiBlock &altar_cmp, Cmp::UUID &altar_uuid )
{
  auto [_, inventory_type, _] = Utils::Player::get_inventory( reg() );
  if ( inventory_type == "" ) return false;
  const auto &item = Sys::ItemStore::instance().get( inventory_type );
  // blood vials are drunk, never offered
  if ( item.is_blood() or not item.is_offerable() ) return false;

  auto is_carrying_tool = [&]() { return item.item_type.contains( "item.shovel" ) or item.item_type.contains( "item.dowsingrod" ); };

  // only spent tools can be offered
  if ( is_carrying_tool() and Utils::Player::get_inventory_wear_level( reg() ) > 0 ) { return false; }

  // the altar refuses an offering whose NPC it has already summoned up to max_instances, otherwise the item is consumed for nothing
  if ( const auto spawn_npc = item.get_offering_npc_spawn_effect();
       spawn_npc and spawn_npc->max_instances > 0 and Utils::Npc::count_spawned_by( reg(), altar_uuid ) >= spawn_npc->max_instances )
  {
    return false;
  }

  // an offering whose rewards are all for another kind of altar is refused (e.g. nightshade at the crypt altar)
  const auto reward = item.get_offering_reward( altar_cmp.get_kind() );
  if ( not reward and not item.get_rewards<Cmp::OfferingAction>().empty() ) return false;

  // the altar may refuse the offering (e.g. an offering whose NPC is already summoned), so only consume the item once it has accepted
  if ( not grant_offering_reward( altar_entity, altar_cmp, altar_uuid, reward, item.get_action<Cmp::OfferingAction>().anim() ) ) return false;

  SPDLOG_INFO( "Player made an offering: {}", item.item_type );
  const auto offering_action = Utils::Player::apply_action_from_item_store<Cmp::OfferingAction>( reg(), item.item_type );
  play_action_sfx( offering_action );
  trigger_side_effects( offering_action, Cmp::Position( altar_cmp.position, altar_cmp.size ), altar_entity );
  Factory::Player::destroy_inventory( reg(), item.item_type );
  // the offering has left the inventory, so an inventory reward item can take its place
  if ( reward and not reward->item.empty() )
  {
    // items dropped by a summoning offering are bound to the summoned NPC, e.g. Azazel stays until its jewelry is offered
    std::function<void( entt::entity )> on_created;
    if ( offering_action.side_effects().spawn_npc )
    {
      on_created = [this, summoner = altar_uuid]( entt::entity item_entt )
      { reg().emplace_or_replace<Cmp::Npc::SummonOffering>( item_entt, summoner ); };
    }
    offering_for_item( altar_cmp, *reward, on_created );
  }
  return true;
}

bool AltarSystem::grant_offering_reward( entt::entity altar_entity, Cmp::Altar::MultiBlock &altar_cmp, Cmp::UUID &altar_uuid,
                                         const std::optional<Cmp::ActionReward> &reward, const Sys::SpriteKey &anim )
{
  using AltarEffect = Cmp::ActionReward::AltarEffect;
  // an extra life lights the altar instead, and may still be refused
  if ( reward and reward->item.empty() and reward->wealth <= 0 and reward->altar == AltarEffect::EXTRA_LIFE )
  {
    return offering_for_extra_life( altar_entity, altar_cmp, altar_uuid );
  }

  play_offering_anim( altar_cmp, anim );
  // no reward, or an item reward: offering_for_item() is called once the offering has left the inventory
  if ( not reward or not reward->item.empty() ) return true;
  if ( reward->wealth > 0 )
  {
    offering_for_wealth( reward->wealth );
    return true;
  }

  switch ( reward->altar )
  {
    case AltarEffect::TOXIC_IMMUNITY:
      offering_for_toxic_immunity( reward->tick );
      return true;
    case AltarEffect::EXTRA_LIFE: // handled above
    case AltarEffect::NONE:
      return true;
  }
  return false;
}

void AltarSystem::offering_for_item( const Cmp::Altar::MultiBlock &altar_cmp, const Cmp::ActionReward &reward,
                                     const std::function<void( entt::entity )> &on_created )
{
  if ( reward.target == Cmp::ActionReward::Target::DEFAULT )
  {
    get_systems_event_queue().trigger( Events::CreateItemEvent( Utils::Player::get_position( reg() ),
                                                                Sys::ItemStore::instance().pick_item( reward.item ), "drop_loot", 0.f, false, 0,
                                                                entt::null, on_created, /*sting=*/true, /*player_reward=*/true ) );
    return;
  }
  grant_item_reward( reward, Cmp::Position( altar_cmp.position, altar_cmp.size ), entt::null, on_created );
}

void AltarSystem::offering_for_wealth( int wealth )
{
  Utils::Player::get_wealth( reg() ).wealth += wealth;
  m_sound_bank.get_effect( "get_loot" ).play();
  // signal UI to flash
  reg().emplace_or_replace<Cmp::FlashUIWealth>( reg().create() );
}

void AltarSystem::offering_for_toxic_immunity( int tick )
{
  // offering again restarts the timer. PlayerSystem keeps the PlayerStats flag in sync, but set it now so
  // immunity applies from this frame
  reg().emplace_or_replace<Cmp::Player::ToxicImmunity>( Utils::Player::get_entity( reg() ), sf::seconds( static_cast<float>( tick ) ) );
  Utils::Player::get_stats( reg() ).set_toxic_immune( true );
}

bool AltarSystem::offering_for_extra_life( entt::entity altar_entity, const Cmp::Altar::MultiBlock &altar_cmp, Cmp::UUID &altar_uuid )
{
  // refuse the offering while an extra life is already active, so it isn't wasted
  if ( Utils::Player::player_has_extra_life( reg() ) ) return false;

  if ( not Utils::Player::get_projected_position( reg() ).findIntersection( altar_cmp ) ) return false;

  // the player respawns at the crypt start position
  Cmp::Player::ExtraLife extra_life;
  extra_life.altar_uuid = altar_uuid;

  // the altar stays lit while the extra life is held, see Factory::Player::remove_player_extra_life()
  activate_altar( altar_entity, altar_cmp, altar_uuid, Factory::Altar::kExtraLifeParticleTag );
  // both go on the player so they transfer between scenes
  reg().emplace_or_replace<Cmp::FlashUIExtraLife>( Utils::Player::get_entity( reg() ) );
  reg().emplace_or_replace<Cmp::Player::ExtraLife>( Utils::Player::get_entity( reg() ), extra_life );
  m_sound_bank.get_effect( "witches_jar_offering" ).play();
  return true;
}

void AltarSystem::activate_altar( entt::entity altar_entity, const Cmp::Altar::MultiBlock &altar_cmp, Cmp::UUID &altar_uuid,
                                  const char *particle_tag )
{
  auto *anim_cmp = reg().try_get<Cmp::AnimData>( altar_entity );
  if ( not anim_cmp ) return;
  const Sys::SpriteKey active_sprite_type = Factory::Altar::get_altar_sprite( anim_cmp->m_sprite_type, true );
  if ( anim_cmp->m_sprite_type == active_sprite_type ) return;

  anim_cmp->m_sprite_type = active_sprite_type;
  const sf::Vector2f particle_offset{ 8.f, 24.f };
  Factory::Particle::add_crypt_altar_ps( m_reg, particle_tag, 0.5, 25.f, altar_uuid, altar_cmp.position + particle_offset, 5000 );
  m_sound_bank.get_effect( "crypt_altar_activate" ).play();
}

void AltarSystem::play_offering_anim( const Cmp::Altar::MultiBlock &altar_cmp, const Sys::SpriteKey &anim )
{
  if ( not anim.empty() )
  {
    float altar_offering_anim_height = Sys::SpriteStore::instance().get( anim ).sprite_size().y;
    // get the center (topleft coord), then adjust to center the altar_offering_anim, then adjust for altar_offering_anim height
    Cmp::Position new_pos( altar_cmp.getCenter() - sf::Vector2{ 7.f, 28.f } - sf::Vector2{ 0.f, altar_offering_anim_height },
                           Constants::kGridSizePxF );
    Factory::Altar::create_altar_offering_anim( reg(), new_pos, anim );
  }

  reg().emplace_or_replace<Cmp::Altar::ActivationTimer>( Utils::Player::get_entity( reg() ) );
}

} // namespace Game::Sys
