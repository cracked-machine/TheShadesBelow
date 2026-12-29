#ifndef SRC_SYSTEMS_PLAYERSYSTEM_HPP__
#define SRC_SYSTEMS_PLAYERSYSTEM_HPP__

#include <Components/Direction.hpp>
#include <Components/Player/Mortality.hpp>
#include <Components/Random.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>
#include <Utils/Cardinal.hpp>

#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>
#include <entt/entity/fwd.hpp>
#include <optional>

// clang-format off
namespace Game::Events { class DropInventoryEvent; class PlayerActionEvent; class PlayerMortalityEvent; class PlayerPullEvent; class UpdatePlayerPositionEvent; class WeaponHitEvent; }
namespace Game::Sprites { class SpriteSheet; }
namespace Game::Cmp { class LerpPosition; class Position; class AnimData; class RectBounds; class BaseAction; struct ActionReward; }
namespace Game::Cmp::Npc { class Shockwave; }
namespace Game::Cmp::Peristent { class EffectsVolume; } 
namespace Game::PathFinding { class SpatialHashGrid; }
// clang-format on

namespace Game::Sys
{

//! @brief Drives player movement, animation, obstacle push/pull, hazard collision and mortality.
class PlayerSystem : public BaseSystem
{
public:
  //! @brief Construct a new Player System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  //! @param scenemanager_event_dispatcher
  PlayerSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank, entt::dispatcher &scenemanager_event_dispatcher );

  //! @brief init the weak pointer for the pathfinding navmesh
  //! @param npc_navmesh
  //! @param player_navmesh
  //! @param open_navmesh
  void init( const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &player_navmesh,
             const PathFinding::SpatialHashGridSharedPtr &open_navmesh )
  {
    m_npc_navmesh = npc_navmesh;
    m_player_navmesh = player_navmesh;
    m_open_navmesh = open_navmesh;
    // the navmeshes were rebuilt from the registry, so whatever position we last synced no longer applies
    m_last_written_pos.reset();
  }

  //! @brief Update the player system.
  //! @param dt
  void update( sf::Time dt );

  //! @brief Pull the player towards the centre of any gravity well they are inside: a wormhole's singularity or a
  //! Flooded crypt whirlpool (see Sys::find_attractor_well_containing()), at that well's force.
  //! @note NpcSystem pulls the NPCs. Flying or dead players are not pulled, nor is the player while collision
  //! detection is off (see on_player_pull_event()).
  //! @param dt
  void update_gravity_well_pull( sf::Time dt );

  //! @brief Stop the player's damage cooldown timer.
  void disable_damage_cooldown();

  //! @brief Restart the player's damage cooldown timer.
  void enable_damage_cooldown();

  //! @brief Force the player's very next damage check to land regardless of the damage cooldown timer.
  void force_expire_damage_cooldown();

private:
  //! @brief Distance (px) from a gravity well's centre within which the player is no longer pulled.
  static constexpr float kGravityWellDeadZonePx = 0.5f;

  //! @brief True while a recent push/pull obstacle move is still suppressing player movement.
  bool movement_suppressed();

  //! @brief Computes the scaled movement vector for the current frame from the player's raw input
  //! direction. Returns std::nullopt if the player has no directional input.
  //! @param dt frame delta time
  //! @param apply_speed_penalty whether to factor in Utils::Player::get_speed_penalty - only the main
  //!        position update does; push/pull obstacle checks move at the base movement speed
  std::optional<Cmp::Direction> compute_step_direction( sf::Time dt, bool apply_speed_penalty );

  //! @brief Compute and apply the player's per-frame movement, resolving collisions against
  //! obstacles/hazards per axis and sliding along a wall via an edge-nudge when blocked on one axis.
  //! @param dt
  void update_player_position( sf::Time dt );

  //! @brief Change to animation spritesheet for the players current direction.
  void update_player_animation();

  //! @brief Check if the player is dead
  //! @note This checks if the Cmp::Player::Mortality == State::DEAD, not check Cmp:PlayerStats (that is other system responsibility).
  void check_player_mortality();

  //! @brief Update InventoryItem action effects on player for Tick::SLOW.
  //! @note NPC actions (e.g. Cmp::ProximityAction, Cmp::CollisionAction and Cmp::ProjectileAction) are excluded. See NpcSystem.
  //! @param dt
  void apply_timed_action_side_effects( sf::Time dt );

  //! @brief Advance the Cmp::Player::RepelNpc timer, removing the component once it expires, and stain the player
  //!        red (Cmp::AbsoluteTint) while it is active.
  //! @param dt
  void update_repel_npc( sf::Time dt );

  //! @brief Advance the Cmp::Player::ToxicImmunity timer, removing the component once it expires, and keep
  //!        Cmp::PlayerStats::is_toxic_immune() in sync with it.
  //! @param dt
  void update_toxic_immunity( sf::Time dt );

  //! @brief Update the player hearbeat based on their tachycardia/bradycardia toxicity.
  //! @param dt
  void update_heartbeat( sf::Time dt );

  //! @brief Change the player's luck by 1 point for every Cmp::Persist::LuckDropRate seconds of gameplay (0 = disabled): it
  //! rises in the crypt and drops everywhere else.
  //! @param dt
  void update_luck_drift( sf::Time dt );

  //! @brief Show the player's stat changes (Cmp::PlayerStats::take_pending_lines()) in a popup above them, at most once
  //! a second so continuous changes add up into one popup rather than one per frame.
  //! @param dt
  void update_stat_popup( sf::Time dt );

  //! @brief Is player position illuminated by a light source.
  //! @return true
  //! @return false
  bool is_player_in_light();

  //! @brief Update the carry action timers and apply the stat modifiers for inventory item
  //! @param dt
  void apply_inventory_modifiers( sf::Time dt );

  //! @brief Update the proximity action timers and apply the stat modifiers for proximity to plant life.
  //! @param dt
  void apply_plant_proximity_modifiers( sf::Time dt );

  //! @brief Drop a proximity_action reward (loot or item) on a random free cell beside its source.
  //! @param reward The reward; its max_instances caps the drops over the source's lifetime.
  //! @param source The source's bounds, e.g. the plant's whole footprint.
  //! @param source_entt The source world item entity; its Cmp::DropCount tracks the drops.
  void drop_proximity_reward( const Cmp::ActionReward &reward, const Cmp::Position &source, entt::entity source_entt );

  //! @brief Set the player on fire if Cmp::Toxicity::Phototoxia is 100% and they are illuminated, put the fire out otherwise
  void set_player_on_fire();

  //! @brief Damage the player if they are hit by a burning particle (lava fireball, ember), then knock them back
  //! or kill them.
  //! @note Respects the player damage cooldown. The particle is destroyed by the hit.
  //! @param tag_suffix Particle sprites whose tag contains this are checked, e.g. Cmp::Particle::EmberParticleSprite::kTagSuffix
  //! @param damage Health removed from the player per hit
  //! @param death_state Mortality state the player is put into if the hit kills them
  void check_burning_particle_collision( std::string_view tag_suffix, int damage,
                                         Cmp::Player::Mortality::State death_state = Cmp::Player::Mortality::State::IGNITED );

  //! @brief Damage tick for every fume cloud (Cmp::FumeCloud) whose player tick has reached its damage interval: reset
  //! the tick and, if the player is standing in the cloud, alive, grounded and colliding, take the cloud's player damage,
  //! flash the red vignette (Cmp::Player::TookDamage) and play a random "coughN" sfx. At zero health they die as the
  //! cloud's damage says. See Sys::FumeSystem.
  void check_fume_damage();

  //! @brief Damage tick for every running lightning apparatus (Cmp::University::Apparatus) whose player tick has reached
  //! its damage interval: reset the tick and, if the player is in its room, alive and colliding, take its player damage,
  //! flash the red vignette (Cmp::Player::TookDamage) and play the "damage_player" sfx. At zero health they die as its
  //! "player_death" says. The bolts are drawn by Sys::UniversityApparatusSystem.
  void check_apparatus_damage();

  //! @brief Attempt to knock the player back one cell, away from the source of the particle that hit them.
  //! Does nothing if every candidate cell is blocked or hazardous.
  //! @param emitter_pos World position the particle was emitted from
  void try_particle_knockback( sf::Vector2f emitter_pos );

  //! @brief Send mortality event if player fear/despair is 100%
  void kill_player_if_stats_are_max();

  //! @brief Add, remove and update NoteParticleSprite as the player interacts with the "item.elderflute".
  void update_note_particles();

  //! @brief Move a selected Cmp::Moveable obstacle by one step in the direction the player is pushing/pulling.
  //! @param target_position
  void move_obstacle( const sf::FloatRect &target_position );

  //! @brief Check if the player is pushing a moveable obstacle and move it if so.
  //! @param dt
  void check_player_can_push( sf::Time dt );

  //! @brief Check if the player is pulling a moveable obstacle and move it if so.
  //! @param dt
  void check_player_can_pull( sf::Time dt );


  //! @brief Blink the player if damage cooldown was activated.
  void blink_player();

  //! @brief Checks if the player's movement to a given position is valid
  //! Validates whether the player can move to the specified position by checking
  //! for collisions with walls, boundaries, or other obstacles in the game world.
  //! @param player_position The target position to validate for player movement
  //! @return true if the movement is valid and allowed, false otherwise
  bool is_valid_move( const sf::FloatRect &target_position );

  //! @brief Start the hazard balance window (Cmp::Player::HazardBalance) after a move into a lethal hazard
  //! cell was blocked. No-op if the player is already balancing.
  //! @param hazard_entt The lethal hazard cell that blocked the move.
  //! @param hazard_cell_dir Direction from the player towards the hazard cell.
  void begin_hazard_balance( entt::entity hazard_entt, Utils::Cardinal hazard_cell_dir );

  //! @brief Advance the hazard balance window, if active. Pressing the direction opposite the hazard returns
  //! the player 1px back from the hazard (Cmp::Player::HazardBalance::safe_pos); once Cmp::Persist::HazardBalanceTimeout expires the player falls in.
  //! @param dt Frame delta.
  //! @return true if the player is still balancing this frame (movement must stay frozen).
  bool update_hazard_balance( sf::Time dt );

  //! @brief Set the walk sprite matching `last_dir` and restart its cycle. Used when switching back from a
  //! sprite sheet with a different frame count (flying, wobble).
  //! @param anim_cmp The player's animation component.
  //! @param last_dir The player's last facing direction.
  void restore_walk_sprite( Cmp::AnimData &anim_cmp, sf::Vector2f last_dir );

  //! @brief Various ways in which the player can die. Starts the death animation loop.
  //! @param ev
  void on_player_mortality_event( Game::Events::PlayerMortalityEvent ev );

  //! @brief An NPC's weapon (e.g. the Watchman's gun) hit the player: unless the player is dead/dying or in their damage
  //! cooldown, apply the attacking NPC's projectile_action (npc.json, via Events::NpcProjectileEvent), restart the damage
  //! cooldown and play the hurt sfx. At zero health the player is HAUNTED. Ignores targets other than the player.
  //! @param event
  void on_weapon_hit_event( const Game::Events::WeaponHitEvent &event );

  //! @brief Move the player. This is the only place that writes the player's Cmp::Position, so that the NPC and
  //! open navmeshes are always updated along with it: a navmesh entry left behind in the old cell breaks NPC
  //! pathfinding. Everything else triggers Events::UpdatePlayerPositionEvent.
  //! @param event Holds the player's new top-left world position.
  void on_update_player_position_event( const Game::Events::UpdatePlayerPositionEvent &event );

  //! @brief Drag the player by an external force (e.g. a wormhole's gravity well). Each axis is applied only if
  //! is_valid_move() allows it, so the player is never pulled into walls, obstacles or lethal hazards.
  //! Ignored while the player is flying, balancing on a hazard edge, or collision detection is off.
  //! @param event Holds the displacement to apply.
  void on_player_pull_event( const Game::Events::PlayerPullEvent &event );

  //! @brief Move the player's entry in the NPC and open navmeshes from the bucket for `old_position` to the
  //! bucket for the player's current position, and record that position in m_last_written_pos.
  //! @param old_position The world position the navmeshes currently hold the player at.
  void sync_player_navmesh( sf::Vector2f old_position );

  //! @brief Promotes any Cmp::Player::PendingNoPath entity to a real Cmp::Player::NoPath - if the player is no longer
  //! standing on it - and inserts it into m_player_navmesh.
  void promote_pending_no_path();

  //! @brief Use this to send events to the scene manager
  entt::dispatcher &m_scenemanager_event_dispatcher;

  //! @brief Synchronizes the action stat modifiers.
  sf::Time m_timed_action_sync_clock;

  //! @brief Gameplay time accumulated towards the next 1 point luck change. See Cmp::Persist::LuckDropRate.
  sf::Time m_luck_drift_timer;

  //! @brief Time since the last stat popup. See update_stat_popup().
  sf::Time m_stat_popup_timer{ sf::seconds( 1.f ) };

  //! @brief Weak pointer to the pathfinding navmesh.
  PathFinding::SpatialHashGridWeakPtr m_npc_navmesh;

  //! @brief All grid positions that block player movement
  PathFinding::SpatialHashGridWeakPtr m_player_navmesh;

  //! @brief All grid positions that are open (not blocked) for movement
  PathFinding::SpatialHashGridWeakPtr m_open_navmesh;

  //! @brief The player position last written by on_update_player_position_event, which is where the navmeshes
  //! hold the player. Empty until the first update after init(). If the player's Cmp::Position differs from
  //! this, something modified the component directly instead of triggering Events::UpdatePlayerPositionEvent.
  std::optional<sf::Vector2f> m_last_written_pos;

  //! @brief Axis of the last successfully committed player movement, used only to decide which axis
  //! `update_player_position` resolves first each frame (see the axis-favoring fix in that function).
  //! Deliberately separate from Cmp::LastDirection, which tracks facing intent for dig/interact checks
  //! and must keep updating even when the player is blocked - unlike this, which must not.
  Cmp::Direction m_last_committed_axis{ sf::Vector2f{ 1.f, 0.f } };

  //! @brief Number of "coughN" sfx in res/json/audio.json.
  static constexpr int kCoughSfxCount = 5;
  //! @brief Picks which of the "cough1".."cough5" sfx plays, see check_fume_damage().
  Cmp::RandomInt m_cough_picker{ 1, kCoughSfxCount };

  const std::string kPlayerFireTag = "graveyard.player.particle.flame";
  bool m_player_is_on_fire = false;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_PLAYERSYSTEM_HPP__
