#ifndef SRC_COMPONENTS_NPC_WATCHMANSEARCHLIGHT_HPP__
#define SRC_COMPONENTS_NPC_WATCHMANSEARCHLIGHT_HPP__

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <Utils/Cardinal.hpp>
#include <entt/entity/entity.hpp>

namespace Game::Cmp::Npc
{

//! @brief Per-Watchman sweeping searchlight-cone state, plus the (per-entity) gunfire fire-rate
//! state machine, since each Watchman's cone sweeps and spots the player independently.
struct WatchmanSearchlight
{
  //! @brief Radians accumulator driving the sin() sweep; randomized at spawn so multiple
  //! Watchmen don't sweep in lockstep.
  float sweep_phase{ 0.f };

  //! @brief Last known non-zero facing angle (radians), derived from Cmp::Direction.
  //! Used as the sweep's center angle, and as the fallback when Cmp::Direction == {0,0}.
  float last_facing_angle{ 0.f };

  //! @brief Unit vector for the cone's current sweep direction, recomputed every tick.
  sf::Vector2f cone_direction{ 1.f, 0.f };

  //! @brief True once the sweeping cone has caught the player — while true the beam tracks the
  //! player directly instead of continuing its sin() sweep, until they escape cone range.
  bool locked_on_player{ false };

  //! @brief Facing angle (radians) toward where the player was last spotted, refreshed every tick while locked on.
  float last_spotted_angle{ 0.f };

  //! @brief Time left facing last_spotted_angle after losing the player, before going back to the idle direction
  //! changes. Set to Cmp::Persist::NpcWatchmanSpottedMemory on every tick the player is seen.
  sf::Time spotted_memory_timer{ sf::Time::Zero };

  //! @brief Time spent in the current idle pause (Cmp::Persist::NpcWatchmanIdlePause); only advances while the
  //! Watchman is standing sentry (not locked onto and not physically moving toward the player).
  sf::Time idle_direction_timer{ sf::Time::Zero };

  //! @brief The cardinal direction the Watchman is currently facing/patrolling while idle.
  Utils::Cardinal idle_direction;

  //! @brief False until the idle cardinal direction has been picked at least once.
  bool idle_direction_initialized{ false };

  //! @brief Cells to walk in idle_direction once the pause after the idle turn is over.
  int idle_steps_planned{ 0 };

  //! @brief Cells left of the idle walk under way, taken by NpcSystem::update_watchman_idle_walk.
  int idle_steps_remaining{ 0 };

  //! @brief Abandon the idle walk, planned or under way. A step in progress still finishes.
  void cancel_idle_walk()
  {
    idle_steps_planned = 0;
    idle_steps_remaining = 0;
  }

  //! @brief Per-entity timer, reused for both the cock->fire delay (NpcWatchmanGunFireRate) and
  //! the fire->cock reload delay (NpcWatchmanGunReloadRate) — only one phase is ever active.
  sf::Time gunfire_timer{ sf::Time::Zero };

  //! @brief True once the gun has been cocked and is counting down to fire.
  bool gun_cocked{ false };

  //! @brief False until the Watchman has fired at least once — the very first cock on initial
  //! target acquisition happens immediately (no reload delay); every cock after that waits out
  //! NpcWatchmanGunReloadRate.
  bool gun_ever_fired{ false };

  //! @brief The player footprint (a Cmp::FootStepTimer entity) the Watchman is walking to, after its beam lit it;
  //! entt::null when not tracking. Cleared once reached, once it fades away, or on lock-on to the player.
  entt::entity footstep_target{ entt::null };

  //! @brief Creation time, on WatchmanSystem's clock, of the freshest footprint followed so far. Only fresher
  //! footprints are followed, so the Watchman moves along the trail and never doubles back.
  sf::Time footstep_trail_time{ sf::Time::Zero };
};

} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_WATCHMANSEARCHLIGHT_HPP__
