#include <Audio/SoundBank.hpp>
#include <Components/AbsoluteAlpha.hpp>
#include <Components/AbsoluteRenderOffset.hpp>
#include <Components/AnimData.hpp>
#include <Components/Health.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Particle/FurnitureExplosionParticleSprite.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Player/Mortality.hpp>
#include <Components/Player/TookDamage.hpp>
#include <Components/Position.hpp>
#include <Components/SceneSettings/CollisionDetection.hpp>
#include <Components/Stats/BaseAction.hpp>
#include <Components/Stats/PlayerStats.hpp>
#include <Components/UUID.hpp>
#include <Components/University/Apparatus.hpp>
#include <Components/University/ApparatusConfig.hpp>
#include <Components/University/ApparatusMultiBlock.hpp>
#include <Components/University/Desk.hpp>
#include <Components/University/Lever.hpp>
#include <Components/University/Room.hpp>
#include <Components/University/SteamVapourCell.hpp>
#include <Components/ZOrderValue.hpp>
#include <Events/DestroyNpcEvent.hpp>
#include <Events/PlayerMortalityEvent.hpp>
#include <Events/SpawnFumesEvent.hpp>
#include <Factory/LightningFactory.hpp>
#include <Factory/ParticleFactory.hpp>
#include <Factory/UniversityFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Shaders/FumeShader.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/Stores/ApparatusStore.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Systems/UniversityApparatusSystem.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <ranges>
#include <string>
#include <utility>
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
  std::set<std::string> wanted;
  for ( auto [apparatus_entt, apparatus_cmp] : reg().view<Cmp::University::Apparatus>().each() )
  {
    if ( apparatus_cmp.state == State::IDLE ) continue;
    const auto &config = Sys::ApparatusStore::instance().get( apparatus_cmp.type );
    apparatus_cmp.elapsed += dt;
    if ( apparatus_cmp.state == State::WARMUP ) { update_warmup( apparatus_entt, apparatus_cmp, config ); }
    else
    {
      apparatus_cmp.since_damage += dt;
      update_active( apparatus_entt, apparatus_cmp, config );
    }

    if ( apparatus_cmp.state == State::WARMUP ) wanted.insert( config.warmup.sfx );
    if ( apparatus_cmp.state == State::ACTIVE ) wanted.insert( config.activation.sfx );
  }
  play_sounds( wanted );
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

  // steam's damage is dealt by the systems of those standing in it, see Sys::FumeSystem
  if ( config.activation.effect == Cmp::University::ApparatusConfig::Effect::LIGHTNING and
       apparatus_cmp.since_damage >= config.activation.damage_interval )
  {
    apparatus_cmp.since_damage -= config.activation.damage_interval;
    strike_room( apparatus_entt, apparatus_cmp, config );
  }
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
          },
  } );
}

void UniversityApparatusSystem::deactivate(
    entt::entity apparatus_entt, Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config
)
{
  apparatus_cmp.state = Cmp::University::Apparatus::State::IDLE;
  apparatus_cmp.elapsed = sf::Time::Zero;
  set_render_offset( apparatus_entt, config, {} );
  if ( reg().valid( apparatus_cmp.overlay ) ) reg().destroy( apparatus_cmp.overlay );
  apparatus_cmp.overlay = entt::null;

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
  const sf::FloatRect room_px = Utils::Grid::cell_to_px( room_cells );
  // anyone in the room is hit
  const auto is_hit = [&]( const sf::FloatRect &rect ) { return rect.findIntersection( room_px ).has_value(); };

  std::vector<sf::Vector2f> struck;
  if ( const auto player_px = damage_player( is_hit, config ) ) struck.push_back( *player_px );

  if ( config.activation.npc_damage > 0 )
  {
    // collect first: a killed NPC's handlers destroy entities
    std::vector<std::pair<entt::entity, sf::Vector2f>> npcs;
    for ( auto [npc_entt, npc_cmp, npc_pos_cmp, npc_health_cmp] : reg().view<Cmp::Npc::NPC, Cmp::Position, Cmp::Health>().each() )
    {
      if ( is_hit( npc_pos_cmp ) ) npcs.emplace_back( npc_entt, npc_pos_cmp.getCenter() );
    }
    for ( const auto &[npc_entt, npc_px] : npcs )
    {
      if ( not reg().valid( npc_entt ) ) continue;
      struck.push_back( npc_px );
      if ( Utils::Player::apply_damage( reg(), npc_entt, static_cast<float>( config.activation.npc_damage ) ) )
      {
        get_systems_event_queue().trigger( Events::DestroyNpcEvent( npc_entt ) );
        SPDLOG_INFO( "NPC {} killed by {}", static_cast<int>( npc_entt ), apparatus_cmp.type );
      }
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

std::optional<sf::Vector2f>
UniversityApparatusSystem::damage_player( const std::function<bool( const sf::FloatRect & )> &is_hit, const Cmp::University::ApparatusConfig &config )
{
  if ( config.activation.player_damage <= 0 ) return std::nullopt;
  if ( not Utils::scene_setting<Cmp::SceneSettings::CollisionDetection>( reg() ).enabled ) return std::nullopt;

  for ( auto [pc_entt, player_cmp, player_stats_cmp, player_mort_cmp, player_pos_cmp] :
        reg().view<Cmp::Player::Character, Cmp::PlayerStats, Cmp::Player::Mortality, Cmp::Position>().each() )
  {
    // dont spam death events while the player is already dying or dead
    if ( player_mort_cmp.state != Cmp::Player::Mortality::State::ALIVE ) continue;
    if ( not is_hit( player_pos_cmp ) ) continue;

    player_stats_cmp.apply( { Cmp::Stats::Health{ -config.activation.player_damage }, {}, {}, {}, {}, {} } );
    player_mort_cmp.last_damage_cause = config.activation.player_death;
    // flash the red vignette, see Sprites::RedVignetteShader
    reg().emplace_or_replace<Cmp::Player::TookDamage>( pc_entt );
    m_sound_bank.get_effect( "damage_player" ).play();

    if ( player_stats_cmp.health() <= 0 )
    {
      get_systems_event_queue().trigger( Events::PlayerMortalityEvent( config.activation.player_death, Utils::Player::get_position( reg() ) ) );
    }
    return player_pos_cmp.getCenter();
  }
  return std::nullopt;
}

void UniversityApparatusSystem::set_render_offset( entt::entity apparatus_entt, const Cmp::University::ApparatusConfig &config, sf::Vector2f shake )
{
  const sf::Vector2f offset = Sys::SpriteStore::instance().get( config.sprite ).render_offset() + shake;
  if ( offset == sf::Vector2f{} ) { reg().remove<Cmp::AbsoluteRenderOffset>( apparatus_entt ); }
  else { reg().emplace_or_replace<Cmp::AbsoluteRenderOffset>( apparatus_entt, offset ); }
}

void UniversityApparatusSystem::play_sounds( const std::set<std::string> &wanted )
{
  for ( const auto &name : m_playing )
  {
    if ( wanted.contains( name ) ) continue;
    auto &effect = m_sound_bank.get_effect( name );
    effect.setLooping( false );
    effect.stop();
  }
  for ( const auto &name : wanted )
  {
    auto &effect = m_sound_bank.get_effect( name );
    effect.setLooping( true );
    if ( effect.getStatus() != sf::Sound::Status::Playing ) effect.play();
  }
  m_playing = wanted;
}

} // namespace Game::Sys
