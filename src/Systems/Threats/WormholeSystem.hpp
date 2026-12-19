#ifndef SRC_SYSTEMS_THREATS_WORMHOLESYSTEM_HPP__
#define SRC_SYSTEMS_THREATS_WORMHOLESYSTEM_HPP__

#include <Components/Position.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <entt/entity/fwd.hpp>

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

#include <optional>

#include <Systems/BaseSystem.hpp>

namespace Game::Sys
{

//! @brief Drives the wormhole hazard's lifecycle: spawns a wormhole at a random valid location,
//! teleports the player (and other colliding actors) to a new random location on collision, then
//! despawns and respawns the wormhole. Cycle: spawn -> player collision -> teleport -> despawn -> repeat.
class WormholeSystem : public BaseSystem
{
public:
  //! @brief Distinguishes the initial wormhole spawn from later respawns, controlling which position-picking strategy spawn_wormhole() uses.
  enum class SpawnPhase {
    //! @brief First spawn of the scene: uses the persisted seeded position.
    InitialSpawn,
    //! @brief Subsequent spawn after a despawn: picks a fresh random position.
    Respawn
  };

  //! @brief Construct a new Wormhole System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  WormholeSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief init the weak pointer for the pathfinding navmesh
  //! @param npc_navmesh
  //! @param reserved_sm
  //! @param world_tile_sm world-tile lookup kept in sync when clear_footprint() recreates tiles (see Scene::m_world_tile_sm)
  //! @param item_sm Ground world items (see Scene::m_item_sm).
  //! @param hazard_sm Sinkhole/corruption cells (see Scene::m_hazard_sm).
  //! @param ghost_navmesh plant-permeable NPC navmesh (see Scene::m_ghost_navmesh)
  //! @param open_navmesh obstacle-ignoring NPC navmesh (see Scene::m_open_navmesh)
  void init( const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &reserved_sm = nullptr,
             const PathFinding::SpatialHashGridSharedPtr &world_tile_sm = nullptr,
             const PathFinding::SpatialHashGridSharedPtr &item_sm = nullptr,
             const PathFinding::SpatialHashGridSharedPtr &hazard_sm = nullptr,
             const PathFinding::SpatialHashGridSharedPtr &ghost_navmesh = nullptr,
             const PathFinding::SpatialHashGridSharedPtr &open_navmesh = nullptr )
  {
    m_npc_navmesh = npc_navmesh;
    m_reserved_sm = reserved_sm;
    m_world_tile_sm = world_tile_sm;
    m_item_sm = item_sm;
    m_hazard_sm = hazard_sm;
    m_ghost_navmesh = ghost_navmesh;
    m_open_navmesh = open_navmesh;
  }

  //! @brief Track actors colliding with the wormhole via Cmp::PendingTeleport, drop the component if
  //! an actor stops colliding before its countdown completes, and once every jump candidate's
  //! countdown has elapsed, teleport them all to new random locations and respawn the wormhole.
  //! @note TeleportSystem ticks the countdowns and fades the candidates out. A Cmp::PendingTeleport holding an
  //! event belongs to another (delayed) teleport and is ignored here.
  void check_player_wormhole_collision();

  //! @brief Pull the player towards the singularity of any wormhole whose gravity well they are inside.
  //! @note See find_gravity_well_containing(). NpcSystem pulls the NPCs. Flying or dead players are not pulled, nor
  //! is the player while collision detection is off (see PlayerSystem::on_player_pull_event()).
  //! @param dt
  void update_gravity_well( sf::Time dt );

  //! @brief The centre of the singularity whose gravity well contains the centre of `pos`.
  //! The well is a circle of Cmp::Persist::GravityWellDiameter grid cells centred on the singularity.
  //! @param reg
  //! @param pos The actor's bounds.
  //! @return std::optional<sf::Vector2f> std::nullopt if `pos` is in no well, or the well's diameter or
  //! Cmp::Persist::GravityWellForce is zero.
  static std::optional<sf::Vector2f> find_gravity_well_containing( entt::registry &reg, const Cmp::Position &pos );

  //! @brief Time since the current jump sequence started (the oldest wormhole Cmp::PendingTeleport timer), zero if none.
  //! With Cmp::Persist::WormHoleWaitForPlayer, NPCs can wait in the singularity for the player, so the sequence
  //! is timed by the player's own timer instead (zero if the player is not a jump candidate).
  //! @param reg
  //! @return sf::Time
  static sf::Time jump_sequence_elapsed( entt::registry &reg );

  //! @brief Whether the player is a jump candidate and the sequence has passed Cmp::Persist::WormholeAbortThreshold.
  //! The player is then committed to the teleport and cannot take off. See Sys::FlyingSystem.
  //! @param reg
  //! @return bool
  static bool is_player_committed_to_jump( entt::registry &reg );

  //! @brief Find a valid spawn position, remove any obstacle/loot/NPC container occupying it, and
  //! attach the wormhole's Singularity/MultiBlock/AnimData components there.
  //! @param phase InitialSpawn uses the persisted seeded position; Respawn picks a fresh random one
  void spawn_wormhole( SpawnPhase phase );

private:
  //! @brief Fraction of the fade out at which NPCs stop while a wormhole waits for the player (Cmp::Persist::WormHoleWaitForPlayer).
  static constexpr float kWaitingNpcFadeCap = 0.5f;

  //! @brief Distance (px) from the singularity's centre within which the player is no longer pulled.
  static constexpr float kGravityWellDeadZonePx = 0.5f;

  //! @brief A player flying over the singularity aborts the whole jump sequence (all candidates, no teleport,
  //! no wormhole respawn) unless it has passed Cmp::Persist::WormholeAbortThreshold.
  //! With Cmp::Persist::WormHoleWaitForPlayer only the player drops out; the NPCs carry on waiting for them.
  //! @return bool true if the player is flying over the singularity before the threshold - skip this frame's jump processing.
  bool abort_jump_if_flying_over();

  //! @brief Remove all entities within the `bounds` and replace them with new world tiles (Cmp::WorldTile).
  //! @param bounds The world-space rect to sweep for occupying entities.
  void clear_footprint( const sf::FloatRect &bounds );

  //! @brief Call `fn` with each live NPC navmesh (generic, ghost, open), so cells walkable before a change stay walkable after it.
  //! @param fn Called with a PathFinding::SpatialHashGrid &.
  template <typename Fn> void for_each_npc_navmesh( Fn &&fn )
  {
    for ( const auto &weak_navmesh : { m_npc_navmesh, m_ghost_navmesh, m_open_navmesh } )
    {
      if ( auto navmesh = weak_navmesh.lock() ) fn( *navmesh );
    }
  }

  //! @brief Remove the wormhole's Singularity and MultiBlock components (and its AnimData), effectively despawning it.
  void despawn_wormhole();

  //! @brief Search for a valid, unoccupied position to spawn the wormhole, retrying with an
  //! incrementing seed until one is found that doesn't collide with walls, graves, altars, crypts,
  //! or hazard cells.
  //! @param initial_rng_seed Starting seed to search from; 0 means unseeded/random
  //! @return The chosen entity and its position, or {entt::null, {}} if no valid location was found
  //!         after the maximum number of attempts
  std::pair<entt::entity, Cmp::Position> find_spawn_location( unsigned long initial_rng_seed );

  //! @brief Used for teleported entities to be re-inserted into the pathfinding navmesh.
  PathFinding::SpatialHashGridWeakPtr m_npc_navmesh;

  //! @brief Plant-permeable NPC navmesh, kept in sync like m_npc_navmesh.
  PathFinding::SpatialHashGridWeakPtr m_ghost_navmesh;

  //! @brief Obstacle-ignoring NPC navmesh, kept in sync like m_npc_navmesh.
  PathFinding::SpatialHashGridWeakPtr m_open_navmesh;

  //! @brief Positions occupied by entities that procgen/algorithmic code must not modify.
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;

  //! @brief World-tile lookup; destroyed/recreated tiles are removed/re-inserted to keep it in sync.
  PathFinding::SpatialHashGridWeakPtr m_world_tile_sm;

  //! @brief Ground world items (see Scene::m_item_sm).
  PathFinding::SpatialHashGridWeakPtr m_item_sm;

  //! @brief Sinkhole/corruption cells (see Scene::m_hazard_sm).
  PathFinding::SpatialHashGridWeakPtr m_hazard_sm;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_THREATS_WORMHOLESYSTEM_HPP__
