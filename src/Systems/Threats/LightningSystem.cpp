#include <Audio/SoundBank.hpp>
#include <Components/AnimData.hpp>
#include <Components/FractalCurve.hpp>
#include <Components/Inventory/WearLevel.hpp>
#include <Components/Inventory/WorldItem.hpp>
#include <Components/Particle/LightningRodParticleSprite.hpp>
#include <Components/Persistent/LightningDamage.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Player/TookDamage.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/SceneSettings/CurrentScene.hpp>
#include <Components/Stats/BaseAction.hpp>
#include <Components/UUID.hpp>
#include <Events/LightningEvent.hpp>
#include <Events/PlayerMortalityEvent.hpp>
#include <Events/SwapWorldItemEvent.hpp>
#include <Factory/LightningFactory.hpp>
#include <Factory/ParticleFactory.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderGameSystem.hpp>
#include <Systems/Render/RenderSystem.hpp>
#include <Systems/Threats/LightningSystem.hpp>
#include <Utils/Maths.hpp>
#include <Utils/Optimizations.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Vertex.hpp>

#include <algorithm>
#include <utility>

namespace Game::Sys
{

LightningSystem::LightningSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseSystem( reg, window, sound_bank )
{
  // retrieve a sink handle for the event, register the member function as an event listener and keep the connection alive (ignore returned object)
  std::ignore = get_systems_event_queue().sink<Events::LightningEvent>().connect<&Sys::LightningSystem::on_lightning_event>( this );
}

void LightningSystem::reset()
{
  m_trigger_lightning = false;
  m_target_entt = entt::null;
  m_player_smoke_uuid.reset();
  m_breaking_rod_entt = entt::null;
  m_rod_break_elapsed = sf::Time::Zero;
}

void LightningSystem::on_lightning_event( Events::LightningEvent ev )
{
  // only the graveyard updates this system: a strike queued anywhere else would wait and hit on the next visit there
  if ( Utils::scene_setting<Cmp::SceneSettings::CurrentScene>( reg() ).id != Cmp::SceneSettings::SceneId::GRAVEYARD )
  {
    SPDLOG_WARN( "Lightning side effect ignored: lightning only strikes in the graveyard" );
    return;
  }
  m_trigger_lightning = true;
  m_target_entt = ev.target_entt == entt::null ? find_lightning_target() : ev.target_entt;
  m_colours = ev.colours;
}

entt::entity LightningSystem::find_lightning_target()
{
  // A working lightning rod on screen takes the strike, otherwise the player is struck.
  for ( auto [worlditem_entt, worlditem_cmp, worlditem_pos_cmp] : reg().view<Cmp::WorldItem, Cmp::Position>().each() )
  {
    if ( worlditem_cmp.item_type != "item.lightningrod" ) continue;
    if ( not Utils::is_visible_in_view( Sys::RenderSystem::get_world_view(), worlditem_pos_cmp ) ) continue;
    auto *wearlevel = reg().try_get<Cmp::Inventory::WearLevel>( worlditem_entt );
    if ( not wearlevel or wearlevel->m_level <= 0 ) continue;
    return worlditem_entt;
  }
  return Utils::Player::get_entity( reg() );
}

void LightningSystem::update( sf::Time dt )
{
  if ( m_trigger_lightning and not lightning_strike_exists() )
  {
    m_trigger_lightning = false;
    const auto target_entt = std::exchange( m_target_entt, entt::null );

    if ( reg().valid( target_entt ) and reg().any_of<Cmp::Player::Character>( target_entt ) ) { strike_player(); }
    else if ( reg().valid( target_entt ) and reg().any_of<Cmp::WorldItem>( target_entt ) )
    {
      auto *worlditem_pos = reg().try_get<Cmp::Position>( target_entt );
      auto *wearlevel = reg().try_get<Cmp::Inventory::WearLevel>( target_entt );
      const bool is_lightning_rod = reg().get<Cmp::WorldItem>( target_entt ).item_type == "item.lightningrod";

      // a worn out lightning rod is no longer a valid target, so the player takes the strike instead
      if ( is_lightning_rod and worlditem_pos and wearlevel and wearlevel->m_level > 0 )
      {
        float lightning_dmg = Sys::PersistSystem::get<Cmp::Persist::LightningDamage>( reg() ).get_value();
        wearlevel->m_level = std::max( 0.f, wearlevel->m_level - lightning_dmg );
        if ( wearlevel->m_level <= 0 )
        {
          // only one rod is tracked at a time: if another is still glowing, break it now
          if ( m_breaking_rod_entt != entt::null ) break_lightning_rod( m_breaking_rod_entt );

          // play the glowing animation once; the rod breaks in update() once kRodBreakDelay has elapsed
          reg().emplace_or_replace<Cmp::AnimData>(
              target_entt,
              Cmp::AnimData::Config{ .sprite_type = "sprite.item.lightningrod.glowing", .enabled = true, .anim_type = Cmp::AnimType::ONESHOTHOLD } );
          m_breaking_rod_entt = target_entt;
          m_rod_break_elapsed = sf::Time::Zero;
        }
        create_lightning_strike( *worlditem_pos );
        auto uuid = Cmp::UUID::generate();
        Factory::Particle::add_smoke( reg(), "player.lightning.particle.smoke", uuid, worlditem_pos->getCenter(), 50000 );
        m_player_smoke_uuid.reset();
      }
      else if ( is_lightning_rod ) { strike_player(); }
    }
  }

  // update the position so that it follows player, but only if the player was struck
  if ( m_player_smoke_uuid )
  {
    const auto player_pos = Utils::Player::get_position( reg() );
    Factory::Particle::update_position( reg(), *m_player_smoke_uuid, sf::Vector2f( player_pos.x() + 8.f, player_pos.y() ) );
  }

  if ( m_breaking_rod_entt != entt::null )
  {
    m_rod_break_elapsed += dt;
    if ( m_rod_break_elapsed >= kRodBreakDelay ) break_lightning_rod( m_breaking_rod_entt );
  }

  Factory::Lightning::destroy_expired_strikes( reg() );
  Factory::Particle::delete_expired_particle_sprites( reg(), "player.lightning.particle.smoke" );
  Factory::Particle::delete_expired_particle_sprites( reg(), std::string( Cmp::Particle::LightningRodParticleSprite::kTag ) );
}

void LightningSystem::break_lightning_rod( entt::entity rod_entt )
{
  m_breaking_rod_entt = entt::null;

  // the rod may have been picked up or destroyed while it was glowing
  if ( not reg().valid( rod_entt ) or not reg().all_of<Cmp::WorldItem, Cmp::Position>( rod_entt ) ) return;
  if ( reg().get<Cmp::WorldItem>( rod_entt ).item_type != "item.lightningrod" ) return;

  // copy the position: the swap event replaces this entity's components
  const Cmp::Position rod_pos = reg().get<Cmp::Position>( rod_entt );

  // speed falls off as lifetime_ratio^4, so a particle travels speed * lifetime / 5:
  // 160px/s over 2s reaches ~4 grid blocks (64px) for the longest-lived particles
  auto rod_particle_uuid = Cmp::UUID::generate();
  Factory::Particle::add_lightningrod_ps( reg(), std::string( Cmp::Particle::LightningRodParticleSprite::kTag ), 20, 2.f, 160.f, 20.f,
                                          rod_particle_uuid, rod_pos.position, rod_pos.position.y );
  m_sound_bank.get_effect( "bomb_detonate" ).play();

  // swap out "item.lightningrod" for "item.lightningrod.broken"
  get_systems_event_queue().trigger( Events::SwapWorldItemEvent( rod_entt, "item.lightningrod.broken", "tool_break" ) );
}

void LightningSystem::strike_player()
{
  const auto player_pos = Utils::Player::get_position( reg() );
  int lightning_dmg = Sys::PersistSystem::get<Cmp::Persist::LightningDamage>( reg() ).get_value();
  Cmp::BaseAction lightning_action( Cmp::Stats::Health{ -lightning_dmg }, {}, {}, {}, {}, {} );
  Utils::Player::get_stats( reg() ).apply( lightning_action );
  reg().emplace_or_replace<Cmp::Player::TookDamage>( Utils::Player::get_entity( reg() ) );

  if ( Utils::Player::get_stats( reg() ).health() <= 0 )
  {
    get_systems_event_queue().trigger( Events::PlayerMortalityEvent( Cmp::Player::Mortality::State::SHOCKED, player_pos ) );
  }

  create_lightning_strike( player_pos );
  m_player_smoke_uuid = Cmp::UUID::generate();
  Factory::Particle::add_smoke( reg(), "player.lightning.particle.smoke", *m_player_smoke_uuid, player_pos.getCenter(), 50000 );
}

bool LightningSystem::lightning_strike_exists()
{
  auto ls_view = reg().view<Cmp::LightningStrike>();
  return not ls_view.empty();
}

void LightningSystem::create_lightning_strike( const Cmp::Position &target_pos )
{
  // make sure the origin is within the game view (not world y=0!)
  const sf::Vector2f origin_pos( target_pos.getCenter().x, target_pos.y() - ( RenderSystem::get_world_view().getSize().y / 2 ) );
  Factory::Lightning::create_strike( reg(), origin_pos, target_pos.getCenter(), m_colours );
  m_sound_bank.get_effect( "lightning_strike" ).play();
}

} // namespace Game::Sys
