#ifndef SRC_SYSTEMS_THREATS_WATCHMANSYSTEM_HPP__
#define SRC_SYSTEMS_THREATS_WATCHMANSYSTEM_HPP__

#include <Components/UUID.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <SceneControl/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

#include <vector>

// clang-format off
namespace Game::Cmp { class Position; }
namespace Game::Events { struct PlayerNoiseEvent; }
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
  void init( const PathFinding::SpatialHashGridSharedPtr &item_sm = nullptr, const PathFinding::SpatialHashGridSharedPtr &hazard_sm = nullptr )
  {
    m_item_sm = item_sm;
    m_hazard_sm = hazard_sm;
  }

  //! @brief Rate-limit and trigger Watchman NPC spawning in the graveyard scene
  //! @param dt Delta time since last update call
  void update( sf::Time dt );

  //! @brief Set the Watchman spawn cells to the graveyard's levelgen 'path' cells.
  //! @param scene_data The graveyard scene data, holding the levelgen path positions.
  void set_graveyard_spawn_positions( const Scene::SceneData &scene_data );

  //! @brief Set the Watchman spawn cells to the village's Cmp::Village::Path cells.
  //! Call after the pathways are generated.
  void set_village_spawn_positions();

  //! @brief Set the Watchman spawn cells to the university's corridor and main room floor, excluding the utility rooms,
  //! the authored (objective) rooms, the cells in and around the spawn area, and any lever, chest or room door.
  //! Call after the building is generated and its levers, chests and doors are placed.
  //! @param scene_data The university scene data, for the map size and spawn area.
  //! @param spatial_map The building's structure grid, see Utils::University::structure_at().
  void set_university_spawn_positions( const Scene::SceneData &scene_data, const PathFinding::SpatialHashGrid &spatial_map );

  //! @brief Spawn Watchmen at once, ignoring the spawn cooldown, until Cmp::Persist::NpcWatchmanSpawnMax are present.
  //! Spawning still needs the player's infamy to reach Cmp::Persist::NpcWatchmanSpawnInfamy, and a free spawn cell.
  void spawn_max_watchmen();

private:
  //! @brief A Watchman not locked onto the player turns to face them once they come within this many grid cells
  //! (Chebyshev distance, so diagonals count).
  static constexpr int kFacePlayerRangeCells{ 2 };

  //! @brief Every Watchman on screen that isn't locked onto the player turns its searchlight towards the noise, and keeps
  //!        it there for Cmp::Persist::NpcWatchmanSpottedMemory, as if it had spotted the player there.
  void on_player_noise_event( const Events::PlayerNoiseEvent &event );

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
