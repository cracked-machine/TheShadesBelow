#ifndef SRC_COMPONENTS_NPC_NPC_HPP__
#define SRC_COMPONENTS_NPC_NPC_HPP__

#include <Components/Npc/Facing.hpp>
#include <Components/Npc/HazardDamage.hpp>
#include <Components/Npc/Wander.hpp>
#include <Components/Stats/ActionSet.hpp>
#include <Components/Stats/BaseActionFwd.hpp>
#include <Components/WeaponDamage.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Systems/Stores/StoreKey.hpp>

#include <optional>
#include <typeindex>
#include <typeinfo>
#include <vector>

namespace Game::Cmp::Npc
{

//! @brief ECS component holding an NPC's sprite animation set, lerp parameter,
//! and the currently active gameplay-stat action modifiers with their elapsed times.
class NPC
{
public:
  //! @brief Default constructor. Leaves sprite_type_list empty and the lerp speed at 0.
  NPC() = default;

  //! @brief Construct an NPC with a single sprite type.
  //! @param sprite_type The sprite to use, wrapped into a single-element sprite_type_list.
  //! @param lerp_speed Interpolation speed used when smoothing this NPC's movement.
  NPC( Sys::SpriteKey sprite_type, float lerp_speed )
      : sprite_type_list( std::vector<Sys::SpriteKey>{ std::move( sprite_type ) } ),
        m_lerp_speed( lerp_speed )
  {
  }

  //! @brief Construct an NPC with multiple sprite types (e.g. for animation).
  //! @param sprite_type_list The list of sprites, see res/json/npc.json.
  //! @param lerp_speed Interpolation speed used when smoothing this NPC's movement.
  NPC( std::vector<Sys::SpriteKey> sprite_type_list, float lerp_speed )
      : sprite_type_list( std::move( sprite_type_list ) ),
        m_lerp_speed( lerp_speed )
  {
  }
  // bool active = true;

  //! @brief The NPC's type key in res/json/npc.json, e.g. "npc.eldermother". Set by Sys::NpcStore.
  Sys::NpcKey npc_type;

  //! @brief The associated sprite. Supports multiple sprites for animation. See res/json/npc.json.
  //! For an NPC with a `facing`, the list is indexed by the way it faces: 4 entries are south, north, east, west;
  //! 2 entries are east, west; 1 entry is mirrored when facing west.
  std::vector<Sys::SpriteKey> sprite_type_list;

  //! @brief Interpolation speed used when smoothing this NPC's movement.
  float m_lerp_speed{ 0 };

  //! @brief Footprint spritesheet this NPC leaves behind as it walks, see "footsteps" in npc.json. Unset (the key is
  //! optional) for NPCs that leave no footprints. Same frame layout as "sprite.player.footsteps".
  std::optional<Sys::SpriteKey> footstep_sprite;

  //! @brief Health points this NPC loses to a hit from each weapon, see "damage_from_weapon" in npc.json. A weapon doing
  //! zero damage can't hurt the NPC (e.g. arrows pass through ghosts).
  WeaponDamage damage_from_weapon;

  //! @brief Wear done to each weapon by hitting this NPC, see "damage_to_weapon" in npc.json.
  WeaponDamage damage_to_weapon;

  //! @brief Health points this NPC loses to each environmental hazard, see "damage_from_hazard" in npc.json.
  HazardDamage damage_from_hazard;

  //! @brief Neighbouring cells the NPC may step to when pathfinding, see "movement": { "compass" } in npc.json.
  PathFinding::QueryCompass compass{ PathFinding::QueryCompass::CARDINAL };

  //! @brief How much grass slows the NPC, 0.0 (not at all) to 1.0 (blocked), see "movement": { "grass_slowdown" } in npc.json.
  float grass_slowdown{ 0.0f };

  //! @brief Whether plants can kill or damage this NPC, see "damage_from_plants" in npc.json.
  bool damage_from_plants{ false };

  //! @brief Whether the NPC keeps moving while the dowsing rod is active, see "ignore_dowsingrod" in npc.json.
  bool ignore_dowsingrod{ false };

  //! @brief Which way the NPC's sprite faces, see "facing" in npc.json. Unset: NpcSystem leaves its sprite alone.
  std::optional<Facing> facing;

  //! @brief The NPC's wander settings, see "wander" in npc.json. Unset: the NPC pathfinds as usual. Set: it gets this
  //! Cmp::Npc::Wander, which replaces its A* pathfinding while the player is out of chase_range.
  std::optional<Wander> wander;

  //! @brief Whether the NPC spins cobwebs on the cells it stops on, see "spins_webs" in npc.json (optional, absent = no).
  //! Set: it gets a Cmp::Npc::WebSpinner.
  bool spins_webs{ false };

  //! @brief Whether light doesn't hold the NPC back, see "ignores_light" in npc.json (optional, absent = no).
  //! Set: it gets a Cmp::Npc::IgnoresLight.
  bool ignores_light{ false };

  //! @brief Whether the NPC never steps onto the player's spawn area, see "avoids_spawn" in npc.json (optional, absent = no).
  //! Set: it gets a Cmp::Npc::AvoidsSpawn.
  bool avoids_spawn{ false };

  //! @brief Get the action/time pair keyed by ActionT. Every action is optional in npc.json: if absent, a zeroed
  //! (no effect) action is inserted, so the returned timer is owned by this NPC. Use has_action() beforehand if
  //! "absent" must be told apart from "present but no effect".
  //! @note The caller includes the ActionT header (e.g. ProximityAction.hpp), which completes ActionTimePair.
  template <typename ActionT>
  ActionTimePair &at()
  {
    return m_actions.at( std::type_index( typeid( ActionT ) ) );
  }
  //! @brief Get the action/time pair keyed by ActionT, or a shared zeroed (no effect) pair if absent.
  template <typename ActionT>
  const ActionTimePair &at() const
  {
    return m_actions.at( std::type_index( typeid( ActionT ) ) );
  }
  //! @brief Whether the NPC has an ActionT, see res/json/npc.json.
  template <typename ActionT>
  [[nodiscard]] bool has_action() const
  {
    return m_actions.contains( std::type_index( typeid( ActionT ) ) );
  }
  //! @brief Add an action keyed by its concrete type.
  template <typename ActionT>
  void emplace( const ActionT &action )
  {
    m_actions.emplace( std::type_index( typeid( ActionT ) ), action );
  }

private:
  //! @brief The action modifiers and their current elapsed time
  ActionSet m_actions;
};
} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_NPC_HPP__
