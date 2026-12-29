#include <Audio/SoundBank.hpp>
#include <Components/AbsoluteAlpha.hpp>
#include <Components/AbsoluteRenderOffset.hpp>
#include <Components/AnimData.hpp>
#include <Components/Hazard/GraveDampCell.hpp>
#include <Components/Health.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Player/Mortality.hpp>
#include <Components/Player/TookDamage.hpp>
#include <Components/Position.hpp>
#include <Components/SceneSettings/CollisionDetection.hpp>
#include <Components/Stats/BaseAction.hpp>
#include <Components/Stats/PlayerStats.hpp>
#include <Components/University/Apparatus.hpp>
#include <Components/University/ApparatusConfig.hpp>
#include <Components/University/ApparatusDamp.hpp>
#include <Components/University/ApparatusMultiBlock.hpp>
#include <Components/University/Lever.hpp>
#include <Components/University/Room.hpp>
#include <Components/ZOrderValue.hpp>
#include <Events/DestroyNpcEvent.hpp>
#include <Events/PlayerMortalityEvent.hpp>
#include <Factory/LightningFactory.hpp>
#include <Factory/UniversityFactory.hpp>
#include <Shaders/GraveDampShader.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/Stores/ApparatusStore.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Systems/UniversityApparatusSystem.hpp>
#include <Utils/Cardinal.hpp>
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
} // namespace

UniversityApparatusSystem::UniversityApparatusSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseSystem( reg, window, sound_bank )
{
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
      update_active( apparatus_entt, apparatus_cmp, config, dt );
    }

    if ( apparatus_cmp.state == State::WARMUP ) wanted.insert( config.warmup.sfx );
    if ( apparatus_cmp.state == State::ACTIVE ) wanted.insert( config.activation.sfx );
  }
  play_sounds( wanted );
  age_damp( dt );
  Factory::Lightning::destroy_expired_strikes( reg() );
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
    entt::entity apparatus_entt, Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config, sf::Time dt
)
{
  if ( apparatus_cmp.elapsed >= config.activation.duration )
  {
    deactivate( apparatus_entt, apparatus_cmp, config );
    return;
  }
  shake( apparatus_entt, config, config.activation.shake, apparatus_cmp.elapsed / config.activation.duration );

  if ( config.activation.effect == Cmp::University::ApparatusConfig::Effect::DAMP )
  {
    apparatus_cmp.since_spread += dt;
    while ( apparatus_cmp.since_spread >= config.activation.damp_spread_interval )
    {
      apparatus_cmp.since_spread -= config.activation.damp_spread_interval;
      spread_damp( apparatus_entt, apparatus_cmp, config );
    }
  }

  if ( apparatus_cmp.since_damage >= config.activation.damage_interval )
  {
    apparatus_cmp.since_damage -= config.activation.damage_interval;
    damage_room( apparatus_entt, apparatus_cmp, config );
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
  apparatus_cmp.since_spread = sf::Time::Zero;
  set_render_offset( apparatus_entt, config, {} );

  // the damp starts over the apparatus itself
  if ( config.activation.effect == Cmp::University::ApparatusConfig::Effect::DAMP )
  {
    const auto &mb_cmp = reg().get<Cmp::University::ApparatusMultiBlock>( apparatus_entt );
    for ( const sf::Vector2i cell : Utils::Grid::cells( Utils::Grid::px_to_cells( mb_cmp ) ) )
    {
      Factory::University::add_apparatus_damp( reg(), apparatus_entt, cell, damp_lifetime( apparatus_cmp, config ) );
    }
  }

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
  damage_room( apparatus_entt, apparatus_cmp, config );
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

sf::Time UniversityApparatusSystem::damp_lifetime( const Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config )
{
  // thick until the run ends (give or take, so the cloud breaks up unevenly), then thinning out
  const sf::Time remaining = std::max( config.activation.duration - apparatus_cmp.elapsed, sf::Time::Zero );
  return remaining + Sprites::GraveDampShader::kFadeOut + sf::seconds( m_damp_jitter.gen() );
}

void UniversityApparatusSystem::spread_damp(
    entt::entity apparatus_entt, const Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config
)
{
  const auto *room_cmp = reg().try_get<Cmp::University::Room>( apparatus_cmp.room );
  if ( not room_cmp ) return;
  const auto &room_cells = static_cast<const sf::IntRect &>( *room_cmp );

  // the cells it has reached: it fills the room's interior (over desks and the apparatus) and never leaves it
  std::vector<bool> reached( static_cast<std::size_t>( room_cells.size.x ) * static_cast<std::size_t>( room_cells.size.y ), false );
  const auto index = [&]( sf::Vector2i cell ) { return Utils::Grid::cell_index( cell - room_cells.position, room_cells.size.x ); };
  std::vector<std::pair<entt::entity, sf::Vector2i>> edge;
  for ( auto [damp_entt, damp_cmp, grave_damp_cmp, pos_cmp] : reg().view<Cmp::University::ApparatusDamp, Cmp::GraveDampCell, Cmp::Position>().each() )
  {
    if ( damp_cmp.apparatus != apparatus_entt ) continue;
    const sf::Vector2i cell = Utils::Grid::px_to_cell( pos_cmp.getCenter() );
    if ( room_cells.contains( cell ) ) reached.at( index( cell ) ) = true;
    if ( grave_damp_cmp.active ) edge.emplace_back( damp_entt, cell );
  }

  // each edge cell takes each free neighbour with a 1 in 2 chance, so the cloud's front billows unevenly
  std::vector<sf::Vector2i> new_cells;
  for ( const auto &[damp_entt, cell] : edge )
  {
    bool can_still_spread = false;
    for ( const Utils::Cardinal dir : Utils::Cardinal() )
    {
      const sf::Vector2i next = cell + dir.step();
      if ( not room_cells.contains( next ) or reached.at( index( next ) ) ) continue;
      can_still_spread = true;
      if ( m_spread_picker.gen() != 0 ) continue;
      reached.at( index( next ) ) = true;
      new_cells.push_back( next );
    }
    if ( not can_still_spread ) reg().get<Cmp::GraveDampCell>( damp_entt ).active = false;
  }
  for ( const sf::Vector2i cell : new_cells )
  {
    Factory::University::add_apparatus_damp( reg(), apparatus_entt, cell, damp_lifetime( apparatus_cmp, config ) );
  }
}

void UniversityApparatusSystem::age_damp( sf::Time dt )
{
  std::vector<entt::entity> expired;
  for ( auto [damp_entt, damp_cmp, grave_damp_cmp] : reg().view<Cmp::University::ApparatusDamp, Cmp::GraveDampCell>().each() )
  {
    grave_damp_cmp.age += dt;
    if ( grave_damp_cmp.age >= grave_damp_cmp.lifetime ) expired.push_back( damp_entt );
  }
  reg().destroy( expired.begin(), expired.end() );
}

void UniversityApparatusSystem::damage_room(
    entt::entity apparatus_entt, const Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config
)
{
  using Effect = Cmp::University::ApparatusConfig::Effect;
  const auto *room_cmp = reg().try_get<Cmp::University::Room>( apparatus_cmp.room );
  if ( not room_cmp ) return;
  const auto &room_cells = static_cast<const sf::IntRect &>( *room_cmp );
  const sf::FloatRect room_px = Utils::Grid::cell_to_px( room_cells );

  // who it hits: anyone in the room for lightning, anyone in its cloud for damp
  std::vector<bool> damp_cells;
  if ( config.activation.effect == Effect::DAMP )
  {
    damp_cells.assign( static_cast<std::size_t>( room_cells.size.x ) * static_cast<std::size_t>( room_cells.size.y ), false );
    for ( auto [damp_entt, damp_cmp, pos_cmp] : reg().view<Cmp::University::ApparatusDamp, Cmp::Position>().each() )
    {
      const sf::Vector2i cell = Utils::Grid::px_to_cell( pos_cmp.getCenter() );
      if ( damp_cmp.apparatus != apparatus_entt or not room_cells.contains( cell ) ) continue;
      damp_cells.at( Utils::Grid::cell_index( cell - room_cells.position, room_cells.size.x ) ) = true;
    }
  }
  const auto damp_at = [&]( sf::Vector2i cell )
  { return room_cells.contains( cell ) and damp_cells.at( Utils::Grid::cell_index( cell - room_cells.position, room_cells.size.x ) ); };
  const auto is_hit = [&]( const sf::FloatRect &rect )
  {
    if ( not rect.findIntersection( room_px ) ) return false;
    if ( config.activation.effect != Effect::DAMP ) return true;
    return std::ranges::any_of( Utils::Grid::cells( Utils::Grid::px_to_cells( rect ) ), damp_at );
  };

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

  if ( config.activation.effect == Effect::LIGHTNING )
  {
    // a bolt to everyone hit; with no one in the room, to a random spot in it
    if ( struck.empty() )
    {
      const sf::Vector2i spot = room_cells.position +
                                sf::Vector2i{ Cmp::RandomInt( 0, room_cells.size.x - 1 ).gen(), Cmp::RandomInt( 0, room_cells.size.y - 1 ).gen() };
      struck.push_back( Utils::Grid::cell_centre_px( spot ) );
    }
    // bolts are drawn one after another: only as many as fit in a damage interval, or they would pile up. Everyone is
    // still damaged
    const sf::Time bolt_time = Factory::Lightning::kStrikeDuration * static_cast<float>( kStrikesPerBolt );
    const auto max_bolts = std::max<std::size_t>( 1, static_cast<std::size_t>( config.activation.damage_interval / bolt_time ) );
    const sf::Vector2f origin = reg().get<Cmp::Position>( apparatus_entt ).getCenter();
    for ( const sf::Vector2f target : struck | std::views::take( max_bolts ) )
    {
      Factory::Lightning::create_strike( reg(), origin, target, kStrikesPerBolt );
    }
    m_sound_bank.get_effect( "lightning_strike" ).play();
  }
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
    if ( config.activation.effect == Cmp::University::ApparatusConfig::Effect::DAMP )
    {
      m_sound_bank.get_effect( "cough" + std::to_string( m_cough_picker.gen() ) ).play();
    }
    else { m_sound_bank.get_effect( "damage_player" ).play(); }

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
