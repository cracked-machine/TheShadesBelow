#ifndef SRC_SYSTEMS_THREATS_NPCSYSTEM_HPP__
#define SRC_SYSTEMS_THREATS_NPCSYSTEM_HPP__

#include <Factory/NpcFactory.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>
#include <Systems/Stores/StoreKey.hpp>

#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <entt/entity/fwd.hpp>

#include <optional>
#include <string_view>

// clang-format off
namespace Game::Sys { class Store; }
namespace Game::Audio { class SoundBank; }
namespace Game::Events { class UpdateNpcPositionEvent; class NpcKnockbackEvent; class DestroyNpcEvent; class WeaponHitEvent; struct CreateNpcEvent; struct CrowDeliveryEvent; struct CrowGuideEvent; struct NpcProximityEvent; struct NpcCollisionEvent; struct NpcProjectileEvent; }
namespace Game::Cmp { class Position; class BaseAction; class AnimData; }
namespace Game::Cmp { class Direction; class LerpPosition; } 
namespace Game::Cmp::Player { class Mortality; } 
namespace Game::Cmp::Npc { class NPC; class Shockwave; struct Crow; struct WatchmanSearchlight; struct Wander; }
namespace Game::PathFinding { class SpatialHashGrid; }
namespace Game::Utils::Collision { struct LightSources; }
namespace Game::Utils { class Cardinal; }
// clang-format on
namespace Game::Sys
{

//! @brief Drives NPC movement, pathfinding, animation, sound effects, and collision handling
//! (container proximity, timed/instant collision actions, knockback) for all NPCs in the scene.
class NpcSystem : public BaseSystem
{
public:
  //! @brief Construct a new Npc System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  NpcSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Set the scene's navmeshes and occupancy grids
  //! @param nav_grids The navmeshes NPCs walk on; Factory::Npc::create_npc picks one per NPC (see Cmp::Npc::NavLayer).
  //! @param reserved_sm
  //! @param loot_sm loot drops, so NPCs don't spawn on them
  //! @param item_sm Ground world items (see Scene::m_item_sm).
  void init( const Factory::Npc::NavGrids &nav_grids, const PathFinding::SpatialHashGridSharedPtr &reserved_sm = nullptr,
             const PathFinding::SpatialHashGridSharedPtr &loot_sm = nullptr, const PathFinding::SpatialHashGridSharedPtr &item_sm = nullptr );

  //! @brief Update the NpcSystem
  //! @param dt Delta time since last update call
  void update( sf::Time dt );

private:
  //! @brief Relocate an NPC and keep its navmesh in sync. This is the only place allowed to write an NPC's
  //! Cmp::Position outside of its own lerp movement. Everything else must trigger an Events::UpdateNpcPositionEvent.
  //! @param event
  void on_update_npc_position_event( const Game::Events::UpdateNpcPositionEvent &event );

  //! @brief Knock an NPC the player hit (melee or arrow) back one cell. Tries the cardinal direction nearest the hit,
  //! then the two perpendicular to it, never back towards the attacker. A cell is only taken if every cell of the NPC's
  //! footprint is walkable on its navmesh, outside the spawn area, free of other NPCs and clear of the player;
  //! otherwise the NPC stays put. The move is made with an Events::UpdateNpcPositionEvent.
  //! @param event
  void on_npc_knockback_event( const Game::Events::NpcKnockbackEvent &event );

  //! @brief A weapon hit an NPC: take its damage_from_weapon (npc.json) from its health and wear the held weapon by its
  //! damage_to_weapon. At zero health the NPC dies (Events::DestroyNpcEvent) with its death effect: a bloodsplat for
  //! gunfire, a bones/twigs burst for the skeleton/Burryman. A hit that doesn't kill plays its destroy_action "oneshot"
  //! sfx and knocks it back along the blow. Ignores targets that aren't NPCs.
  //! @param event
  void on_weapon_hit_event( const Game::Events::WeaponHitEvent &event );

  //! @brief Kill an NPC and keep its navmesh in sync, optionally playing a death animation where it stood. This is
  //! the only place allowed to call Factory::Npc::destroy_npc. Everything else must trigger an Events::DestroyNpcEvent.
  //! @param event
  void on_destroy_npc_event( const Game::Events::DestroyNpcEvent &event );

  //! @brief Spawn an NPC, unless its source item already has `max_instances` live NPCs. This is the only place
  //! allowed to call Factory::Npc::create_npc. Everything else must trigger an Events::CreateNpcEvent.
  //! @param event
  void on_create_npc_event( const Game::Events::CreateNpcEvent &event );

  //! @brief Apply an NPC's Cmp::ProximityAction to the player (see check_npc_proximity()).
  //! @param event
  void on_npc_proximity_event( const Game::Events::NpcProximityEvent &event );

  //! @brief Apply an NPC's Cmp::CollisionAction to the player. Triggered by this system's collision checks and by
  //! systems that own their own NPC collisions (e.g. RuinSystem's shadow hand). The caller handles cooldowns, sfx and death.
  //! @param event
  void on_npc_collision_event( const Game::Events::NpcCollisionEvent &event );

  //! @brief Apply an NPC's Cmp::ProjectileAction to the player, e.g. for the priest's shockwave or the watchman's
  //! gunfire. The caller handles cooldowns, sfx and death.
  //! @param event
  void on_npc_projectile_event( const Game::Events::NpcProjectileEvent &event );

  //! @brief Apply an NPC action to the player stats and notify the grimoire via Events::GrimoireNpcUpdateEvent.
  //! This is the only place NPC actions are applied to the player.
  //! @tparam ActionT The Cmp::BaseAction subclass being applied, e.g. Cmp::SpawnAction.
  //! @param npc_type See res/json/npc.json.
  //! @param action The action to apply.
  //! @return Cmp::BaseAction The applied action, so its side effects can be triggered.
  template <typename ActionT>
  Cmp::BaseAction apply_npc_action( const Sys::NpcKey &npc_type, const Cmp::BaseAction &action );

  //! @brief Apply an NPC's Cmp::SpawnAction once it has been created by Factory::Npc::create_npc.
  //! @param npc_entt The new NPC, or entt::null if creation failed (then nothing is applied).
  void apply_npc_spawn_action( entt::entity npc_entt );

  //! @brief Advance the Cmp::ProximityAction timers of all NPCs, and trigger an Events::NpcProximityEvent for each
  //! NPC in range of the player whose timer has elapsed.
  //! @param dt
  void check_npc_proximity( sf::Time dt );

  //! @brief Lift the least worn world item of type `event.m_item` out of the world and send a courier crow from where it
  //! lay to drop it on a free cell beside the player, so delivery time grows with distance. No op if there is no such item,
  //! the item is in view, a crow is already carrying one, or there is no free cell.
  //! @param event
  void on_crow_delivery_event( const Game::Events::CrowDeliveryEvent &event );

  //! @brief Send a guide crow from the activated altar towards the key grave (see Events::CrowGuideEvent). It is never put
  //! on a navmesh: it flies over everything.
  //! @param event
  void on_crow_guide_event( const Game::Events::CrowGuideEvent &event );

  //! @brief Send a guide crow on its next leg: onto the key grave if it is in view, otherwise to land at the view edge
  //! (clear of the HUD) on the line from the player towards the grave, snapped to a free cell nearby if there is one.
  //! Makes the crow flee if its grave is gone.
  //! @param crow_entt
  //! @param crow_cmp
  //! @param crow_pos_cmp
  //! @param anim_cmp
  void launch_guide_leg( entt::entity crow_entt, Cmp::Npc::Crow &crow_cmp, const Cmp::Position &crow_pos_cmp, Cmp::AnimData &anim_cmp );

  //! @brief Drop a courier crow's carried item on its drop cell, or on the nearest free cell if that one has been taken
  //! since, and clear Cmp::Npc::Crow::carried.
  //! @param crow_cmp
  void drop_crow_item( Cmp::Npc::Crow &crow_cmp );

  //! @brief Take a world item out of the world while an NPC carries it: it leaves the reserved grid and loses its
  //! Cmp::Position, Cmp::AnimData and Cmp::ZOrderValue, keeping every other component (wear level, uuid...).
  //! @param item_entt
  void lift_world_item( entt::entity item_entt );

  //! @brief Put a world item lifted by lift_world_item() back into the world on the grid cell at `cell`.
  //! @param item_entt
  //! @param cell Top-left of the grid cell.
  void place_world_item( entt::entity item_entt, sf::Vector2f cell );

  //! @brief Find a random free cell for `npc_type` in the nearest ring around `source` that has one,
  //! searching outwards up to kNpcSpawnSearchRadius rings.
  //! @param source The spawning source's bounds, e.g. a plant's whole footprint.
  //! @param npc_type See res/json/npc.json.
  //! @return std::optional<sf::Vector2f> top-left of the cell, or nullopt if none was found.
  std::optional<sf::Vector2f> find_nearby_spawn_cell( const Cmp::Position &source, const Sys::NpcKey &npc_type );

  //! @brief The size of an NPC type's sprite, i.e. its footprint once spawned.
  //! @param npc_type See res/json/npc.json.
  static sf::Vector2f npc_sprite_size( const Sys::NpcKey &npc_type );

  //! @brief How many rings out from the source find_nearby_spawn_cell() searches.
  static constexpr int kNpcSpawnSearchRadius = 6;

  //! @brief Create the death animation entity played when an NPC dies.
  //! @param npc_pos_cmp The dying NPC's position.
  //! @param death_anim
  //! @return The new death animation entity.
  entt::entity create_death_anim( const Cmp::Position &npc_pos_cmp, const Sys::SpriteKey &death_anim );

  //! @brief The navmesh an NPC is on (its Cmp::Npc::NavLayer), or nullptr if it has none or the navmesh has expired.
  //! @param npc_entity
  PathFinding::SpatialHashGridSharedPtr navmesh_for( entt::entity npc_entity );

  //! @brief Updates lerp movement for all NPCs
  //! @param dt
  void update_movement( sf::Time dt );

  //! @brief Update lerp movement for specific NPC entity and navmesh
  //! @param navmesh
  //! @param npc_entity
  //! @param dt
  void update_movement_for( PathFinding::SpatialHashGrid &navmesh, entt::entity npc_entity, sf::Time dt );

  //! @brief Update the NPC sfx
  void update_sfx( sf::Time dt );

  //! @brief Each perched Cmp::Npc::Crow randomly waits a while or moves to a random spot along its grave. Fly any fleeing crow in a straight
  //! line away from the player, over all obstacles, and destroy it once it has left the current view. A courier crow
  //! (Cmp::Npc::Crow::carried) flies in to its drop cell, drops its item and flies back out the way it came. A guide crow
  //! (Cmp::Npc::Crow::guide_grave) flies to its landing point and perches there; it flies on (see launch_guide_leg())
  //! when the player comes within Cmp::Persist::NpcCrowGuideApproachDistance or it drops out of view.
  void update_crows( sf::Time dt );

  //! @brief Azazel shoots a straight fireball at the player every Cmp::Persist::AzazelFireballCooldown while on screen,
  //! and is banished once all of its Cmp::Npc::SummonOffering items have been offered.
  void update_azazel( sf::Time dt );

  //! @brief Check for player collision proximity with NPC containers
  void check_npc_container_collision();

  //! @brief Banish the ElderMother when she comes within range of a player carrying a usable ElderFlute.
  void check_elderflute_banish();

  //! @brief Whether the player is flying over an NPC too small (1x1) to reach them.
  //! @param npc_bounds The NPC's collision bounds.
  //! @return bool true if the NPC can't touch the flying player.
  bool is_flying_over( const sf::FloatRect &npc_bounds );

  //! @brief Check Player/NPC collision for Cmp::CollisionActions with zero tick.
  //! @note Player cooldown and knockback are ENABLED.
  void check_once_collision();

  //! @brief Check Player/NPC collision for Cmp::CollisionActions with non-zero tick.
  //! @note Player cooldown and knockback are DISABLED.
  void check_timed_collision( sf::Time dt );

  //! @brief Damage any NPC hit by a burning particle or a furniture shard: any sprite whose tag contains
  //! Cmp::Particle::LavaFireballParticleSprite::kTagSuffix, Cmp::Particle::EmberParticleSprite::kTagSuffix or
  //! Cmp::Particle::FurnitureExplosionParticleSprite::kTagSuffix, by the NPC's "damage_from_hazard" (npc.json) for it.
  //! An NPC killed by fire dies in flames, one killed by shards in a bloodsplat. The particle is destroyed by the hit. Runs whether or not collision
  //! detection is on: that only spares the player.
  void check_burning_particle_collision();

  //! @brief Kill NPCs that come within range of a plant whose proximity_action has a kill_npc side effect. Each NPC in
  //! range is rolled once per proximity_action tick; the plant's own spawns are spared.
  //! A plant worn out by its kills (see Cmp::KillNpcEffect::wear_per_kill) is destroyed via Events::DestroyPlantEvent.
  //! @param dt Frame time, advancing each plant's Cmp::Plant::KillNpcTimer.
  void check_plant_kill_npc( sf::Time dt );

  //! @brief Damage NPCs within range of a plant whose proximity_action has a damage_npc side effect. Each entry's tick,
  //! every NPC of its type in range loses the entry's amount of health, and the plant loses the same amount per NPC
  //! damaged. NPCs taken to zero health die; the plant's own spawns are spared. A plant drained by the damage it deals
  //! is destroyed via Events::DestroyPlantEvent.
  //! @param dt Frame time, advancing each plant's Cmp::Plant::DamageNpcTimers.
  void check_plant_damage_npc( sf::Time dt );

  //! @brief Fume damage (see Sys::FumeSystem):
  //! - For every fume cloud (Cmp::FumeCloud) whose npc tick has reached its damage interval, reset the tick and take the
  //!   cloud's npc damage from every NPC standing in it.
  //! - GraveDamp (Cmp::GraveDampCell) also damages NPCs once per cell entered, by their "damage_from_hazard"
  //!   "grave_damp" (npc.json).
  //! NPCs taken to zero health die via Events::DestroyNpcEvent, with the cloud's npc_death_anim and npc_death_sfx if it has them.
  void check_fume_damage();

  //! @brief For every running lightning apparatus (Cmp::University::Apparatus) whose npc tick has reached its damage
  //! interval, reset the tick and take its npc damage from every NPC in its room. NPCs taken to zero health die via
  //! Events::DestroyNpcEvent, playing its npc_death_anim and npc_death_sfx. The bolts are drawn by Sys::UniversityApparatusSystem.
  void check_apparatus_damage();

  //! @brief Find a suitable knockback position for the player
  //! @param npc_direction
  //! @param npc_bounds The NPC's collision bounds; the player is pushed clear of all of it.
  void find_pushback_position( const Cmp::Direction &npc_direction, const sf::FloatRect &npc_bounds );

  //! @brief Transition the player to HAUNTED and enqueue the mortality event if health has depleted.
  //! @param player_mort
  //! @return true if the player died
  bool check_player_death( Cmp::Player::Mortality &player_mort );

  //! @brief Update pathfinding for all NPCs.
  //! @param dt
  void update_pathfinding( sf::Time dt );

  //! @brief Take the next step of a Watchman's idle walk: straight ahead in its idle direction, without pathfinding.
  //! The walk ends early at a cell that is unwalkable, lit, or occupied by another NPC.
  //! @param navmesh the Watchman's navmesh
  //! @param npc_entity the Watchman
  //! @param searchlight_cmp holds the direction and remaining steps of the walk
  //! @param lights light snapshot for this tick
  //! @return true while the Watchman is mid-step or has just started one
  bool update_watchman_idle_walk( PathFinding::SpatialHashGrid &navmesh, entt::entity npc_entity, Cmp::Npc::WatchmanSearchlight &searchlight_cmp,
                                  const Utils::Collision::LightSources &lights );

  //! @brief Take the next step of a wandering NPC (Cmp::Npc::Wander): straight ahead in its wander direction, without
  //! pathfinding. Once a walk is done or blocked, a new random direction and length (1..walk_max cells) is picked.
  //! @param navmesh the NPC's navmesh
  //! @param npc_entity the wandering NPC
  //! @param wander_cmp holds the direction and remaining steps of the walk
  //! @param lights light snapshot for this tick
  void update_wander( PathFinding::SpatialHashGrid &navmesh, entt::entity npc_entity, Cmp::Npc::Wander &wander_cmp,
                      const Utils::Collision::LightSources &lights );

  //! @brief Spin a cobweb (Cmp::Ruin::Cobweb) under each Cmp::Npc::WebSpinner resting on a cell. Skipped when the cell
  //! is not walkable on the NPC's navmesh, already has an intact cobweb, or holds loot. The cobweb is a plant
  //! ("item.plant.cobweb", see Events::CreatePlantEvent), which PlantSystem only grows on a free world tile.
  void update_web_spinners();

  //! @brief Start a one-cell step in a cardinal direction, without pathfinding: sets the NPC's Cmp::Direction and
  //! Cmp::LerpPosition. Refused when a cell under the NPC's footprint is unwalkable, lit, or occupied by another NPC.
  //! @param navmesh the NPC's navmesh
  //! @param npc_entity the NPC
  //! @param cardinal the direction to step
  //! @param lights light snapshot for this tick
  //! @param lerp_speed step speed; defaults to the NPC's Cmp::Npc::LerpSpeed
  //! @param ignore_occupied step even if another NPC occupies the target cells, e.g. NPCs pulled into a wormhole together
  //! @return true if the step was started
  bool step_straight( PathFinding::SpatialHashGrid &navmesh, entt::entity npc_entity, Utils::Cardinal cardinal,
                      const Utils::Collision::LightSources &lights, std::optional<float> lerp_speed = std::nullopt,
                      bool ignore_occupied = false );

  //! @brief Whether a gravity well (wormhole or whirlpool) holds the NPC (see Sys::find_attractor_well_containing). Flying NPCs
  //! (wisps, crows) never are.
  //! @param npc_entity the NPC
  //! @return bool true if the NPC is pulled instead of pathfinding
  bool is_in_gravity_well( entt::entity npc_entity );

  //! @brief Step each NPC inside a gravity well (wormhole singularity or Flooded crypt whirlpool) one cell towards its
  //! centre, at that well's force (px/s) and ignoring light. NPCs mid-step or already pending a teleport are left alone.
  void update_gravity_well_pull();

  //! @brief Update pathfinding for specific NPC entities and navmesh.
  //! @param navmesh
  //! @param target_pos
  //! @param npc_entity
  //! @param target_illuminated
  //! @param lights light snapshot for this tick; lights not covering the target or NPC block the path
  //! @param always_pathfind pathfind even while the NPC is off-screen, see Utils::Npc::pathfind_toward
  void update_pathfinding_for( PathFinding::SpatialHashGrid &navmesh, const Cmp::Position &target_pos, entt::entity npc_entity,
                               bool target_illuminated, const Utils::Collision::LightSources &lights, bool always_pathfind = false );

  //! @brief Get the flee target for an NPC while the player has Cmp::Player::RepelNpc: the point one cell outside
  //!        `view_bounds` on the ray from the player through the NPC. Once the NPC leaves the view, pathfind_toward
  //!        stops it until the view moves.
  //! @param player_pos
  //! @param npc_pos
  //! @param view_bounds current world view bounds
  //! @return Cmp::Position the flee target, sized as `player_pos`
  Cmp::Position repel_target( const Cmp::Position &player_pos, const Cmp::Position &npc_pos, const sf::FloatRect &view_bounds ) const;

  //! @brief Steer a Burryman towards the nearest world item he has a clear path to, or away from the player
  //! once there are none. He ignores lights, the mimic and repel.
  //! @param navmesh
  //! @param npc_entity
  //! @param player_pos
  //! @param view_bounds current world view bounds
  void update_burryman_pathfinding( PathFinding::SpatialHashGrid &navmesh, entt::entity npc_entity, const Cmp::Position &player_pos,
                                    const sf::FloatRect &view_bounds );

  //! @brief Every Burryman picks up the world items next to him. A carried item keeps its entity, minus
  //! Cmp::Position, Cmp::AnimData and Cmp::ZOrderValue, and is tracked in Cmp::Npc::Burryman::carried.
  //! @param dt
  void update_burryman_pickup( sf::Time dt );

  //! @brief Scatter a Burryman's carried items back into the world, each onto its own free cell near him.
  //! @param burryman_entity
  //! @param burryman_pos The Burryman's position.
  void drop_burryman_items( entt::entity burryman_entity, const Cmp::Position &burryman_pos );

  //! @brief Drop a random cadaver part (item.cadaver.*) where a skeleton died, as a grave's cadaver loot.
  //! @param skeleton_pos The skeleton's position.
  void drop_skeleton_body_part( const Cmp::Position &skeleton_pos );

  //! @brief How many of the nearest world items a Burryman checks for a clear path each pathfinding tick.
  static constexpr std::size_t kBurrymanMaxCandidates = 4;

  //! @brief The world item the Burryman won't steal.
  static constexpr std::string_view kBurrymanIgnoredItem = "item.rottenfood";

  //! @brief How many rings out from the Burryman drop_burryman_items() searches for free cells.
  static constexpr int kBurrymanDropRadius = 4;

  //! @brief How many rings out from the player on_crow_delivery_event() searches for a free drop cell.
  static constexpr int kCrowDropRadius = 3;
  //! @brief How many rings out from its view edge point launch_guide_leg() searches for a free cell for a guide crow.
  static constexpr int kCrowGuideLandingRadius = 1;

  //! @brief Update NPC animation: enable it while the NPC moves, freeze NPCs blinded by the dowsing rod, and turn each
  //! NPC with a Cmp::Npc::Facing to face the way its rule says (see Cmp::Npc::NPC::sprite_type_list).
  //! @param player_centre The player's centre, for Cmp::Npc::Facing::Towards::PLAYER.
  void update_animation( sf::Vector2f player_centre );

  //! @brief Keep each ghost's Cmp::Npc::MoveCompass in step with Cmp::Persist::NpcGhostDiagonalMovement.
  void update_ghost_compass();

  //! @brief track time since last pathfinding update
  sf::Time m_pathfinding_timer;

  //! @brief Track time since last animation frame
  sf::Time m_anim_timer;

  //! @brief Track time since has container activiation check
  sf::Time m_container_timer;

  //! @brief The scene's navmeshes, handed to Factory::Npc::create_npc. The obstacle-aware and plant-permeable ones are
  //! also where free-cell checks look for NPCs.
  Factory::Npc::NavGrids m_nav_grids;

  //! @brief Positions occupied by entities that procgen/algorithmic code must not modify.
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;

  //! @brief Loot drops, so NPCs don't spawn on them.
  PathFinding::SpatialHashGridWeakPtr m_loot_sm;

  //! @brief Ground world items (see Scene::m_item_sm).
  PathFinding::SpatialHashGridWeakPtr m_item_sm;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_THREATS_NPCSYSTEM_HPP__
