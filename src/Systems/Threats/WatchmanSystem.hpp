#ifndef SRC_SYSTEMS_THREATS_WATCHMANSYSTEM_HPP__
#define SRC_SYSTEMS_THREATS_WATCHMANSYSTEM_HPP__

#include <Components/UUID.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

#include <utility>
#include <vector>

// clang-format off
namespace Game::Cmp { class Position; }
// clang-format on

namespace Game::Sys
{

//! @brief Drives the Watchman NPC: rate-limited spawning, searchlight sweep/lock-on behaviour,
//! gunfire cocking/firing timing, and gunfire collision against the player and other NPCs (applied via Events::WeaponHitEvent).
class WatchmanSystem : public BaseSystem
{
public:
  //! @brief Construct a new Watchman System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  WatchmanSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Set the cells Watchmen may spawn on and the grids that veto a spawn cell.
  //! @param path_positions Cells (pixels) Watchmen may spawn on, e.g. levelgen 'path' cells (see SceneData::path_tile_id()),
  //! village paths or university floor.
  //! @param item_sm Ground world items (see Scene::m_item_sm).
  //! @param hazard_sm Sinkhole/corruption cells (see Scene::m_hazard_sm).
  void init( std::vector<sf::Vector2f> path_positions, const PathFinding::SpatialHashGridSharedPtr &item_sm = nullptr,
             const PathFinding::SpatialHashGridSharedPtr &hazard_sm = nullptr )
  {
    m_path_positions = std::move( path_positions );
    m_item_sm = item_sm;
    m_hazard_sm = hazard_sm;
  }

  //! @brief Rate-limit and trigger Watchman NPC spawning in the graveyard scene
  //! @param dt Delta time since last update call
  void update( sf::Time dt );

  //! @brief Spawn Watchmen at once, ignoring the spawn cooldown, until Cmp::Persist::NpcWatchmanSpawnMax are present.
  //! Spawning still needs the player's infamy to reach Cmp::Persist::NpcWatchmanSpawnInfamy, and a free spawn cell.
  void spawn_max_watchmen();

private:
  //! @brief A Watchman not locked onto the player turns to face them once they come within this many grid cells
  //! (Chebyshev distance, so diagonals count).
  static constexpr int kFacePlayerRangeCells{ 2 };

  //! @brief Rate-limit the spawning of Watchman NPCs
  sf::Time m_watchman_spawn_timer;

  //! @brief Create a watchman NPC on a random path cell (see m_path_positions).
  void spawn_watchman();

  //! @brief Advance each Watchman's searchlight sweep phase and recompute its cone direction,
  //! centered on the NPC's current walking direction (falling back to the last known facing
  //! direction while stationary).
  //! @param sight_blockers Walls the beam can't see through, see Utils::Sight::collect_blockers().
  void update_searchlights( sf::Time dt, const std::vector<sf::FloatRect> &sight_blockers );

  //! @brief Turn each Watchman's sprite to face wherever its searchlight points: sweeping, patrolling a cardinal
  //! direction, or locked onto the player, even while standing still. Watchmen have no "facing" in npc.json, so
  //! NpcSystem leaves their sprite to this. Like NpcSystem, leaves them frozen while the dowsing rod is active.
  void update_facing();

  //! @brief Whether any of `sight_blockers` crosses the line between `from` and `to`.
  static bool is_sight_blocked( const std::vector<sf::FloatRect> &sight_blockers, sf::Vector2f from, sf::Vector2f to );

  //! @brief Footprint tracking for Watchmen not locked onto the player: a beam (see update_searchlights) that lights a
  //! player footprint fresher than any followed so far sends the Watchman to it (Cmp::Npc::WatchmanSearchlight::
  //! footstep_target, walked to by NpcSystem). The target is dropped once reached, once it fades, or on lock-on.
  //! Tracking and following carry on while the Watchman is off-screen.
  //! @param sight_blockers Walls the beam can't see through, see Utils::Sight::collect_blockers().
  void update_footstep_tracking( const std::vector<sf::FloatRect> &sight_blockers );

  //! @brief Gameplay time accumulated by update(); the clock footprint creation times are measured on.
  sf::Time m_elapsed{ sf::Time::Zero };

  //! @brief Per-Watchman fire-rate state machine, gated by whether the player is currently
  //! inside that Watchman's searchlight cone.
  void update_gunfire( sf::Time dt );

  //! @brief Test whether any Cmp::Player::NoPath blocker (obstacles, walls, and every
  //! solid multiblock segment — altars, graves, crypts, ruins, plants) crosses the line between
  //! `from` and `to`, so the searchlight can't see/catch the player through cover.
  bool has_line_of_sight( sf::Vector2f from, sf::Vector2f to );

  //! @brief Spawn the gunfire particle effect and play the firing sound effect.
  //! @param npc_pos_cmp
  //! @param npc_uuid_cmp
  void fire_gun( Cmp::Position &npc_pos_cmp, Cmp::UUID &npc_uuid_cmp );

  //! @brief Play the gun-cocking/reload sound effect ahead of the next shot.
  //! @param npc_pos_cmp
  void cock_gun( Cmp::Position &npc_pos_cmp );

  //! @brief Hit the player (Events::WeaponHitEvent) if any active gunfire particle is touching them
  void check_gunfire_player_collision();

  //! @brief Hit (Events::WeaponHitEvent) any NPC the gun can hurt (damage_from_weapon.gun in npc.json) touched by an active gunfire particle
  void check_gunfire_npc_collision();

  //! @brief The only cells (pixels) a Watchman spawns on, see init().
  std::vector<sf::Vector2f> m_path_positions;

  //! @brief Ground world items (see Scene::m_item_sm).
  PathFinding::SpatialHashGridWeakPtr m_item_sm;

  //! @brief Sinkhole/corruption cells (see Scene::m_hazard_sm).
  PathFinding::SpatialHashGridWeakPtr m_hazard_sm;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_THREATS_WATCHMANSYSTEM_HPP__
