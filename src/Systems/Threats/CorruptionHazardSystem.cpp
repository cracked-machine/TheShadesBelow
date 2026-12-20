#include <Systems/Threats/CorruptionHazardSystem.hpp>

#include <Components/Persistent/CorruptionDamage.hpp>
#include <Components/Stats/BaseAction.hpp>
#include <Components/Player/FootstepType.hpp>
#include <Components/Stats/PlayerStats.hpp>
#include <Events/PlayerMortalityEvent.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Utils/Player.hpp>

#include <spdlog/spdlog.h>

namespace Game::Sys
{

template <>
void HazardFieldSystem<Cmp::CorruptionCell>::before_player_contact_check( entt::entity pc_entt )
{
  // default to the scene's footstep SFX; a hazard hit below overrides it with MUD
  const auto default_footstep = m_scene == Cmp::SceneSettings::SceneId::CRYPT ? Cmp::Player::Footstep::Type::STONE : Cmp::Player::Footstep::Type::GRASS;
  reg().emplace_or_replace<Cmp::Player::Footstep>( pc_entt, default_footstep );
}

template <>
bool HazardFieldSystem<Cmp::CorruptionCell>::on_player_contact( entt::entity pc_entt, Cmp::PlayerStats &player_stats, const Cmp::Position &player_pos,
                                                [[maybe_unused]] entt::entity hazard_entt, const Cmp::Position &hazard_pos )
{
  // normal size hitbox for corruption for full area
  if ( not hazard_pos.findIntersection( player_pos ) ) return false;

  reg().emplace_or_replace<Cmp::Player::Footstep>( pc_entt, Cmp::Player::Footstep::Type::MUD );
  auto corruption_dmg = Sys::PersistSystem::get<Cmp::Persist::CorruptionDamage>( reg() ).get_value();
  player_stats.apply( { Cmp::Stats::Health{ -corruption_dmg }, {}, {}, {}, {}, {} } );
  SPDLOG_DEBUG( "Applying corruption damage {}", corruption_dmg );
  // trigger death animation
  if ( player_stats.health() <= 0 )
  {
    get_systems_event_queue().trigger(
        Events::PlayerMortalityEvent( Cmp::Player::Mortality::State::DECAYING, Utils::Player::get_position( reg() ) ) );
  }
  return true;
}

} // namespace Game::Sys
