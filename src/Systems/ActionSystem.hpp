#ifndef SRC_SYSTEMS_ACTIONSYSTEM_HPP__
#define SRC_SYSTEMS_ACTIONSYSTEM_HPP__

#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/System/Clock.hpp>

#include <vector>

// clang-format off
namespace Game::Events { struct PlayerActionEvent; }
// clang-format on

namespace Game::PathFinding
{
class SpatialHashGrid;
}

namespace Game::Sys
{

//! @brief Handles player actions within the game. This system is mainly event-driven, responding to
//! Events::PlayerActionEvent.
class ActionSystem : public BaseSystem
{
public:
  //! @brief Construct a new Action System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  ActionSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief init the weak pointer for the pathfinding navmesh
  //! @param npc_navmesh
  //! @param player_navmesh
  //! @param ghost_navmesh
  //! @param reserved_sm
  void init( const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &player_navmesh,
             const PathFinding::SpatialHashGridSharedPtr &ghost_navmesh = nullptr,
             const PathFinding::SpatialHashGridSharedPtr &reserved_sm = nullptr )
  {
    m_npc_navmesh = npc_navmesh;
    m_player_navmesh = player_navmesh;
    m_ghost_navmesh = ghost_navmesh;
    m_reserved_sm = reserved_sm;
  }

  //! @brief frame updates
  //! @param dt
  void update( sf::Time dt );

private:
  //! @brief Event handler for player actions
  //! @param event
  void on_player_action( const Events::PlayerActionEvent &event );

  //! @brief Uses Cmp::SelectedPosition to mark the targetted Cmp::Obstacle then applies digging damage until the obstacle is destroyed.
  void check_player_dig_obstacle_collision();

  //! @brief The obstacles a dig at `target_entt` hits: the target, and with Cmp::Player::WeaponModEffect::WIDE_FOOTPRINT
  //! installed every other ".main" obstacle in the cells around it.
  //! @param target_entt The obstacle the player dug at.
  //! @param target_pos_cmp The target's position.
  std::vector<entt::entity> dig_footprint( entt::entity target_entt, const Cmp::Position &target_pos_cmp );

  //! @brief Apply one dig hit to an obstacle: add Cmp::Persist::DiggingDamagePerHit (or break it outright with
  //! Cmp::Player::WeaponModEffect::ONE_SHOT installed), then break it at 100 damage or show the hit's cracks.
  //! @param obstacle_entt The obstacle hit. Skipped if it is no longer an obstacle.
  //! @param reserved_sm Un-reserves the obstacle's cells when it breaks.
  void dig_obstacle_hit( entt::entity obstacle_entt, const PathFinding::SpatialHashGridSharedPtr &reserved_sm );

  //! @brief Break the targetted Cmp::LootContainer with a tool via Events::UpdateDmgEvent and DestroyLootContainerEvent
  void check_player_smash_pot();

  //! @brief Break the targetted Curse Tablet (Cmp::WorldItem) with a tool via Events::UpdateDmgEvent
  void check_player_smash_tablet();

  //! @brief Apply wear to the equipped tool via Events::UpdateDmgEvent. No-op if the tool is already broken.
  //! @tparam ShovelWear Persistent wear component used when the shovel is equipped
  template <typename ShovelWear>
  void apply_tool_wear();

  //! @brief Banish up to `max_count` NPCs of type NpcType that are visible in the world view, nearest to `origin` first.
  //! @tparam NpcType NPC tag component, e.g. Cmp::Npc::Ghost
  //! @param origin Distances are measured from here, e.g. the player position.
  //! @param max_count Maximum number of NPCs to banish.
  template <typename NpcType>
  void banish_nearest_npcs( sf::Vector2f origin, int max_count );

  //! @brief With the shovel equipped, hit the mouse-selected NPC next to the player: it loses its damage_from_weapon.shovel
  //! (npc.json) and dies at zero health. NPCs with a shovel damage of 0 can't be hit. At most one hit per
  //! Cmp::Persist::MeleeHitCooldown.
  void check_player_melee_npc_kill();

  //! @brief Send an Events::WeaponHitEvent from the shovel to the target NPC and, with
  //! Cmp::Player::WeaponModEffect::WIDE_FOOTPRINT installed, to every other NPC the shovel can hurt in the cells around it.
  //! @param target_entt The NPC the player hit.
  //! @param target_pos_cmp The target's position.
  void hit_npcs_in_footprint( entt::entity target_entt, const Cmp::Position &target_pos_cmp );

  //! @brief Time since the last shovel melee hit, see check_player_melee_npc_kill().
  sf::Clock m_melee_hit_clock;

  //! @brief Uses Cmp::SelectedPosition to mark the targetted Cmp::Obstacle/Cmp::Moveable entity.
  void select_moveable_obstacle();

  void play_melee_sound();

  //! @brief all grid positions that block NPC pathfinding
  PathFinding::SpatialHashGridWeakPtr m_npc_navmesh;

  //! @brief All grid positions that block ghost NPC pathfinding
  PathFinding::SpatialHashGridWeakPtr m_ghost_navmesh;

  //! @brief All grid positions that block player movement
  PathFinding::SpatialHashGridWeakPtr m_player_navmesh;

  //! @brief Positions occupied by entities that procgen/algorithmic code must not modify.
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;
};
} // namespace Game::Sys

#endif // SRC_SYSTEMS_ACTIONSYSTEM_HPP__
