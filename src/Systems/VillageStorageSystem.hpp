#ifndef SRC_SYSTEMS_VILLAGESTORAGESYSTEM_HPP__
#define SRC_SYSTEMS_VILLAGESTORAGESYSTEM_HPP__

#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

// clang-format off
namespace Game::Cmp { class Position; }
namespace Game::Events { struct PlayerActionEvent; class DestroyLootContainerEvent; }
// clang-format on

namespace Game::Sys
{

//! @brief Opens the village storage items (Cmp::Village::Storage, placed by ProcGen::VillagePropGenerator), and keeps the
//!        watchman navmesh in step when a building's pots or storage break.
//! @details Storage always holds gold. Pressing E while facing one plays "crypt_chest_open" and replaces it with a gold
//!          loot drop ("sprite.crypt.loot.gold") on the same cell. Storage is also a Cmp::LootContainer, so the shovel
//!          (Sys::ActionSystem), arrows and bombs can smash it open: the gold drops the same way, with the pots'
//!          "break_pot" sound and break particles instead. For any other
//!          broken loot container (a pot, broken by Sys::LootSystem), the floor under it is added back to the watchman navmesh.
class VillageStorageSystem : public BaseSystem
{
public:
  //! @brief Construct a new VillageStorageSystem object
  VillageStorageSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Set the scene-owned grids an opened storage item's cell is updated in.
  //! @param npc_navmesh Generic NPC navmesh: the freed cell is added back to it.
  //! @param ghost_navmesh Ghost navmesh: the freed cell is added back to it.
  //! @param player_navmesh Blocking obstacles: the storage item is removed from it.
  //! @param watchman_navmesh Village watchman navmesh (paths and floors): the freed cell is added back to it, also for pots.
  //! @param reserved_sm Scene structures: the storage item is removed from it.
  //! @param loot_sm Loot drops: the gold is added to it.
  void init( const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &ghost_navmesh,
             const PathFinding::SpatialHashGridSharedPtr &player_navmesh, const PathFinding::SpatialHashGridSharedPtr &watchman_navmesh,
             const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &loot_sm );

  //! @brief Track E key releases, so one press opens one storage item (see on_player_action()).
  void update();

private:
  //! @brief Open the storage item the player faces, on a new E press.
  void on_player_action( const Events::PlayerActionEvent &ev );

  //! @brief Smash open a storage item, or free a broken pot's cell for the watchmen.
  void on_destroy_loot_container( const Events::DestroyLootContainerEvent &ev );

  //! @brief Replace a storage item with a gold loot drop, and free its cell in the navmeshes.
  //! @param smashed Broken rather than opened with E: the pot break sound and particles.
  void open( entt::entity storage_entt, bool smashed );

  //! @brief Add the building floor under `pos_cmp` to `navmesh`, unless it is already there.
  void restore_floor( const PathFinding::SpatialHashGridWeakPtr &navmesh, const Cmp::Position &pos_cmp );

  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_npc_navmesh;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_ghost_navmesh;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_player_navmesh;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_watchman_navmesh;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_loot_sm;

  //! @brief E is held down: further ACTIVATE events are the same press.
  bool m_activate_held{ false };
  //! @brief An ACTIVATE arrived since the last update(), see m_activate_held.
  bool m_activate_seen{ false };
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_VILLAGESTORAGESYSTEM_HPP__
