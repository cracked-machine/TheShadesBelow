#include <Audio/SoundBank.hpp>
#include <Components/AbsoluteAlpha.hpp>
#include <Components/AbsoluteRenderOffset.hpp>
#include <Components/AnimData.hpp>
#include <Components/Health.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Particle/FurnitureExplosionParticleSprite.hpp>
#include <Components/Persistent/EffectsVolume.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Player/Mortality.hpp>
#include <Components/Position.hpp>
#include <Components/SceneSettings/CollisionDetection.hpp>
#include <Components/UUID.hpp>
#include <Components/University/Apparatus.hpp>
#include <Components/University/ApparatusConfig.hpp>
#include <Components/University/ApparatusMultiBlock.hpp>
#include <Components/University/Desk.hpp>
#include <Components/University/Lever.hpp>
#include <Components/University/Room.hpp>
#include <Components/University/SteamVapourCell.hpp>
#include <Components/ZOrderValue.hpp>
#include <Events/SpawnFumesEvent.hpp>
#include <Factory/LightningFactory.hpp>
#include <Factory/ParticleFactory.hpp>
#include <Factory/UniversityFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Shaders/FumeShader.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Stores/ApparatusStore.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Systems/UniversityApparatusSystem.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/University.hpp>
#include <Utils/Utils.hpp>

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <ranges>
#include <string>
#include <vector>

namespace Game::Sys
{

namespace
{
//! @brief Strikes per lightning bolt (see Factory::Lightning::create_strike()): a quick flicker, as bolts may jump to
//!        several people each damage tick.
constexpr int kStrikesPerBolt = 2;

//! @brief Base colour of a lightning struck desk's shards: its wood.
constexpr sf::Color kDeskShardColour{ 150, 100, 60 };
} // namespace

UniversityApparatusSystem::UniversityApparatusSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseSystem( reg, window, sound_bank )
{
}

void UniversityApparatusSystem::init(
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &reserved_sm
)
{
  m_npc_navmesh = npc_navmesh;
  m_reserved_sm = reserved_sm;
}

void UniversityApparatusSystem::update( sf::Time dt )
{
  using State = Cmp::University::Apparatus::State;
  SfxLoops requested_loops;
  // each sfx is shared: it plays as the loudest apparatus requesting it wants, pitch included
  const auto request = [&requested_loops]( const std::string &sfx, SfxLoop loop )
  {
    auto [it, inserted] = requested_loops.try_emplace( sfx, loop );
    if ( not inserted and loop.gain > it->second.gain ) it->second = loop;
  };
  for ( auto [apparatus_entt, apparatus_cmp] : reg().view<Cmp::University::Apparatus>().each() )
  {
    if ( apparatus_cmp.state == State::IDLE ) continue;
    const auto &config = Sys::ApparatusStore::instance().get( apparatus_cmp.type );
    apparatus_cmp.elapsed += dt;
    switch ( apparatus_cmp.state )
    {
      case State::IDLE:
        break;
      case State::WARMUP:
        update_warmup( apparatus_entt, apparatus_cmp, config );
        break;
      case State::ACTIVE:
        apparatus_cmp.since_damage += dt;
        // lightning's damage is dealt by Sys::PlayerSystem / Sys::NpcSystem once these reach the damage interval
        if ( config.activation.effect == Cmp::University::ApparatusConfig::Effect::LIGHTNING )
        {
          apparatus_cmp.player_tick += dt;
          apparatus_cmp.npc_tick += dt;
        }
        update_active( apparatus_entt, apparatus_cmp, config );
        break;
      case State::DEACTIVATING:
        update_deactivating( apparatus_cmp, config );
        break;
    }

    switch ( apparatus_cmp.state )
    {
      case State::IDLE:
        break;
      case State::WARMUP:
        request( config.warmup.sfx, SfxLoop{} );
        break;
      case State::ACTIVE:
        request( config.activation.sfx, SfxLoop{} );
        break;
      case State::DEACTIVATING:
      {
        const float progress = std::clamp( apparatus_cmp.elapsed / config.deactivation.duration, 0.f, 1.f );
        request(
            config.activation.sfx,
            SfxLoop{
                .gain = 1.f - progress,
                .pitch = 1.f + ( ( config.deactivation.sfx_end_pitch - 1.f ) * progress ),
            }
        );
        break;
      }
    }
  }
  play_sounds( requested_loops );
  Factory::Lightning::destroy_expired_strikes( reg() );
  Factory::Particle::delete_expired_particle_sprites( reg(), std::string( Cmp::Particle::FurnitureExplosionParticleSprite::kUniversityDeskTag ) );
}

void UniversityApparatusSystem::stop_sounds()
{
  play_sounds( {} );
}

void UniversityApparatusSystem::update_warmup(
    entt::entity apparatus_entt, Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config
)
{
  if ( apparatus_cmp.elapsed >= config.warmup.duration )
  {
    activate( apparatus_entt, apparatus_cmp, config );
    return;
  }
  shake( apparatus_entt, config, config.warmup.shake, apparatus_cmp.elapsed / config.warmup.duration );
}

void UniversityApparatusSystem::update_active(
    entt::entity apparatus_entt, Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config
)
{
  if ( apparatus_cmp.elapsed >= config.activation.duration )
  {
    deactivate( apparatus_entt, apparatus_cmp, config );
    return;
  }
  shake( apparatus_entt, config, config.activation.shake, apparatus_cmp.elapsed / config.activation.duration );

  // the damage of both is dealt by Sys::PlayerSystem / Sys::NpcSystem: steam's from its cloud, see Sys::FumeSystem
  if ( config.activation.effect == Cmp::University::ApparatusConfig::Effect::LIGHTNING and
       apparatus_cmp.since_damage >= config.activation.damage_interval )
  {
    apparatus_cmp.since_damage -= config.activation.damage_interval;
    strike_room( apparatus_entt, apparatus_cmp, config );
  }
}

void UniversityApparatusSystem::update_deactivating( Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config )
{
  if ( apparatus_cmp.elapsed >= config.deactivation.duration ) rearm( apparatus_cmp );
}

void UniversityApparatusSystem::shake(
    entt::entity apparatus_entt, const Cmp::University::ApparatusConfig &config, const Cmp::University::ApparatusConfig::Shake &shake, float progress
)
{
  const float amplitude = shake.start_px + ( ( shake.end_px - shake.start_px ) * progress );
  set_render_offset( apparatus_entt, config, sf::Vector2f{ m_shake.gen(), m_shake.gen() } * amplitude );
}

void UniversityApparatusSystem::activate(
    entt::entity apparatus_entt, Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config
)
{
  apparatus_cmp.state = Cmp::University::Apparatus::State::ACTIVE;
  apparatus_cmp.elapsed = sf::Time::Zero;
  apparatus_cmp.since_damage = sf::Time::Zero;
  // so the first damage lands at once
  apparatus_cmp.player_tick = config.activation.damage_interval;
  apparatus_cmp.npc_tick = config.activation.damage_interval;
  set_render_offset( apparatus_entt, config, {} );

  if ( config.activation.effect == Cmp::University::ApparatusConfig::Effect::STEAM ) release_steam( apparatus_entt, config );

  if ( config.overlay and not reg().valid( apparatus_cmp.overlay ) )
  {
    const auto &pos_cmp = reg().get<Cmp::Position>( apparatus_entt );
    const float zorder = reg().get<Cmp::ZOrderValue>( apparatus_entt ).get();
    const auto overlay_entt = reg().create();
    reg().emplace<Cmp::Position>( overlay_entt, pos_cmp.position, Sys::SpriteStore::instance().get( *config.overlay ).sprite_size() );
    // just over the apparatus
    reg().emplace<Cmp::ZOrderValue>( overlay_entt, zorder + 0.5f );
    reg().emplace<Cmp::AbsoluteAlpha>( overlay_entt, 255 );
    reg().emplace<Cmp::AnimData>(
        overlay_entt,
        Cmp::AnimData::Config{
            .sprite_type = *config.overlay,
            .enabled = true,
        }
    );
    apparatus_cmp.overlay = overlay_entt;
  }

  SPDLOG_INFO( "University {} running", apparatus_cmp.type );
  if ( config.activation.effect == Cmp::University::ApparatusConfig::Effect::LIGHTNING ) strike_room( apparatus_entt, apparatus_cmp, config );
}

void UniversityApparatusSystem::release_steam( entt::entity apparatus_entt, const Cmp::University::ApparatusConfig &config )
{
  // starts over the apparatus itself and fills the room, flowing out through open doors, thick until the run ends then
  // thinning out: its lifetime, not a radius or the room, limits how far it gets
  get_systems_event_queue().trigger( Events::SpawnFumesEvent<Cmp::University::SteamVapourCell>{
      .area = reg().get<Cmp::University::ApparatusMultiBlock>( apparatus_entt ),
      .radius_px = std::nullopt,
      .bounds = std::nullopt,
      .spread_period = config.activation.steam_spread_interval,
      .lifetime = config.activation.duration + Sprites::FumeShaderBase::kFadeOut,
      .damage =
          Cmp::FumeCloud::Damage{
              .player = config.activation.player_damage,
              .npc = config.activation.npc_damage,
              .plant = 0,
              .interval = config.activation.damage_interval,
              .player_death = config.activation.player_death,
              .npc_death_anim = config.activation.npc_death_anim,
              .npc_death_sfx = config.activation.npc_death_sfx,
          },
  } );
}

void UniversityApparatusSystem::deactivate(
    entt::entity apparatus_entt, Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config
)
{
  apparatus_cmp.state = Cmp::University::Apparatus::State::DEACTIVATING;
  apparatus_cmp.elapsed = sf::Time::Zero;
  set_render_offset( apparatus_entt, config, {} );
  if ( reg().valid( apparatus_cmp.overlay ) ) reg().destroy( apparatus_cmp.overlay );
  apparatus_cmp.overlay = entt::null;
  SPDLOG_INFO( "University {} deactivating", apparatus_cmp.type );
}

void UniversityApparatusSystem::rearm( Cmp::University::Apparatus &apparatus_cmp )
{
  apparatus_cmp.state = Cmp::University::Apparatus::State::IDLE;
  apparatus_cmp.elapsed = sf::Time::Zero;

  // the lever springs back, ready to be pulled again
  if ( auto *lever_cmp = reg().try_get<Cmp::University::Lever>( apparatus_cmp.lever ) )
  {
    lever_cmp->enabled = false;
    reg().emplace_or_replace<Cmp::AnimData>(
        apparatus_cmp.lever,
        Cmp::AnimData::Config{
            .sprite_type = "sprite.university.lever",
            .frame_index_offset = Cmp::University::Lever::kClosedSprite,
            .enabled = true,
        }
    );
  }
  SPDLOG_INFO( "University {} stopped", apparatus_cmp.type );
}

void UniversityApparatusSystem::strike_room(
    entt::entity apparatus_entt, const Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config
)
{
  const auto *room_cmp = reg().try_get<Cmp::University::Room>( apparatus_cmp.room );
  if ( not room_cmp ) return;
  const auto &room_cells = static_cast<const sf::IntRect &>( *room_cmp );
  // anyone in the room is hit: only the bolts are drawn here, the damage is dealt by Sys::PlayerSystem / Sys::NpcSystem
  const auto is_hit = [&]( const sf::FloatRect &rect ) { return Utils::University::in_apparatus_room( reg(), apparatus_cmp, rect ); };

  std::vector<sf::Vector2f> struck;
  if ( config.activation.player_damage > 0 and Utils::scene_setting<Cmp::SceneSettings::CollisionDetection>( reg() ).enabled )
  {
    for ( auto [pc_entt, player_cmp, player_mort_cmp, player_pos_cmp] :
          reg().view<Cmp::Player::Character, Cmp::Player::Mortality, Cmp::Position>().each() )
    {
      if ( player_mort_cmp.state == Cmp::Player::Mortality::State::ALIVE and is_hit( player_pos_cmp ) )
      {
        struck.push_back( player_pos_cmp.getCenter() );
      }
    }
  }

  if ( config.activation.npc_damage > 0 )
  {
    for ( auto [npc_entt, npc_cmp, npc_pos_cmp, npc_health_cmp] : reg().view<Cmp::Npc::NPC, Cmp::Position, Cmp::Health>().each() )
    {
      if ( is_hit( npc_pos_cmp ) ) struck.push_back( npc_pos_cmp.getCenter() );
    }
  }

  // a bolt to everyone hit; with no one in the room, to a random spot in it
  if ( struck.empty() )
  {
    const sf::Vector2i spot = room_cells.position +
                              sf::Vector2i{ Cmp::RandomInt( 0, room_cells.size.x - 1 ).gen(), Cmp::RandomInt( 0, room_cells.size.y - 1 ).gen() };
    struck.push_back( Utils::Grid::cell_centre_px( spot ) );
    strike_furniture( spot );
  }
  // bolts are drawn one after another: only as many as fit in a damage interval, or they would pile up. Everyone is
  // still damaged
  const sf::Time bolt_time = Factory::Lightning::kStrikeDuration * static_cast<float>( kStrikesPerBolt );
  const auto max_bolts = std::max<std::size_t>( 1, static_cast<std::size_t>( config.activation.damage_interval / bolt_time ) );
  const sf::Vector2f origin = reg().get<Cmp::Position>( apparatus_entt ).getCenter();
  for ( const sf::Vector2f target : struck | std::views::take( max_bolts ) )
  {
    Factory::Lightning::create_strike( reg(), origin, target, config.activation.lightning_colours, kStrikesPerBolt );
  }
  m_sound_bank.get_effect( "lightning_strike" ).play();
}

void UniversityApparatusSystem::strike_furniture( sf::Vector2i cell )
{
  const auto reserved_sm = m_reserved_sm.lock();
  if ( not reserved_sm ) return;
  const Cmp::Position cell_pos( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF );
  const auto desks = reserved_sm->at( cell_pos );
  const auto desk_it = std::ranges::find_if(
      desks,
      [&]( entt::entity e ) { return reg().valid( e ) and reg().all_of<Cmp::University::Desk, Cmp::Position>( e ); }
  );
  if ( desk_it == desks.end() ) return;
  const entt::entity desk_entt = *desk_it;

  // copy the position: destroying the desk strips the tile's components
  const Cmp::Position desk_pos = reg().get<Cmp::Position>( desk_entt );

  // as a worn out lightning rod's debris (Sys::LightningSystem::break_lightning_rod()): ~4 grid blocks at most
  auto shards_uuid = Cmp::UUID::generate();
  Factory::Particle::add_furniture_explosion_ps(
      reg(),
      std::string( Cmp::Particle::FurnitureExplosionParticleSprite::kUniversityDeskTag ),
      20,
      2.f,
      160.f,
      20.f,
      kDeskShardColour,
      shards_uuid,
      desk_pos.position,
      desk_pos.position.y
  );
  m_sound_bank.get_effect( "bomb_detonate" ).play();

  Factory::University::destroy_desk( reg(), desk_entt, reserved_sm, m_npc_navmesh.lock() );
  SPDLOG_INFO( "University desk {} destroyed by lightning", static_cast<int>( desk_entt ) );
}

void UniversityApparatusSystem::set_render_offset( entt::entity apparatus_entt, const Cmp::University::ApparatusConfig &config, sf::Vector2f shake )
{
  const sf::Vector2f offset = Sys::SpriteStore::instance().get( config.sprite ).render_offset() + shake;
  if ( offset == sf::Vector2f{} ) { reg().remove<Cmp::AbsoluteRenderOffset>( apparatus_entt ); }
  else { reg().emplace_or_replace<Cmp::AbsoluteRenderOffset>( apparatus_entt, offset ); }
}

void UniversityApparatusSystem::play_sounds( const SfxLoops &requested_loops )
{
  for ( const auto &name : m_playing | std::views::keys )
  {
    if ( requested_loops.contains( name ) ) continue;
    auto &effect = m_sound_bank.get_effect( name );
    effect.setLooping( false );
    effect.stop();
  }
  const float effects_volume = Sys::PersistSystem::get<Cmp::Persist::EffectsVolume>( reg() ).get_value();
  for ( const auto &[name, loop] : requested_loops )
  {
    auto &effect = m_sound_bank.get_effect( name );
    effect.setLooping( true );
    effect.setVolume( effects_volume * loop.gain );
    effect.setPitch( loop.pitch );
    if ( effect.getStatus() != sf::Sound::Status::Playing ) effect.play();
  }
  m_playing = requested_loops;
}

} // namespace Game::Sys
