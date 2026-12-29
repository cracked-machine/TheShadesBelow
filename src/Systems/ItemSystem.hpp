#ifndef SRC_SYSTEMS_ITEMSYSTEM_HPP__
#define SRC_SYSTEMS_ITEMSYSTEM_HPP__

#include <Events/CreateItemEvent.hpp>
#include <Events/DestroyitemEvent.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>
#include <Systems/Stores/StoreKey.hpp>

// clang-format off
namespace Game::Events { class UpdateDmgEvent; struct SwapWorldItemEvent; }
// clang-format on

namespace Game::Cmp
{
class Position;
} // namespace Game::Cmp

namespace Game::Sys
{

//! @brief Spawns world item entities (dropped/placed items, seeing stones, explosives) in response to
//! Events::CreateItemEvent, and swaps existing world items in response to Events::SwapWorldItemEvent.
class ItemSystem : public BaseSystem
{
public:
  //! @brief Construct a new Item System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  ItemSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Destroy the Item System object
  ~ItemSystem() {}

  //! @brief init the weak pointers for the spatial grids.
  //! @note Called once early with just `reserved_sm` (items can be created mid-generation), then again with every grid
  //! once the navmeshes exist.
  //! @param reserved_sm
  //! @param npc_navmesh used to find a free cell for spawn_nearby items
  //! @param ghost_navmesh used to find a free cell for spawn_nearby items
  //! @param loot_sm used to find a free cell for spawn_nearby items
  //! @param item_sm Ground world items (see Scene::m_item_sm).
  void init( const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
             const PathFinding::SpatialHashGridSharedPtr &item_sm = nullptr, const PathFinding::SpatialHashGridSharedPtr &npc_navmesh = nullptr,
             const PathFinding::SpatialHashGridSharedPtr &ghost_navmesh = nullptr, const PathFinding::SpatialHashGridSharedPtr &loot_sm = nullptr )
  {
    m_reserved_sm = reserved_sm;
    m_npc_navmesh = npc_navmesh;
    m_ghost_navmesh = ghost_navmesh;
    m_loot_sm = loot_sm;
    m_item_sm = item_sm;
  }

  //! @brief Event handler that forwards to create_world_item(). With `m_spawn_nearby` the item drops on a random free
  //! cell beside the source, unless the source has already dropped `m_max_instances` times over its lifetime.
  //! @param ev
  void on_create_item_event( Game::Events::CreateItemEvent ev );

  //! @param ev
  void on_destroy_item_event( Game::Events::DestroyItemEvent ev );

  //! @brief Event handler that forwards to swap_world_item().
  //! @param ev
  void on_swap_world_item_event( const Events::SwapWorldItemEvent &ev );

  //! @brief Apply wear to the world item
  //! @param ev
  void on_update_dmg_event( const Events::UpdateDmgEvent &ev );

  //! @brief Create a generic world item entity, dispatching to create_explosive() for bombs.
  //! @param pos
  //! @param item Item identifier, e.g. "item.shovel". See res/json/sprite_metadata.json.
  //! @param sfx Sound effect to play on placement, if not empty.
  //! @param sprite_idx Base frame within the item's sprite sheet, e.g. a random variant.
  //! @param zorder
  //! @param sting false: never add a Cmp::Inventory::StingDamage, e.g. the item was foraged with gloves.
  //! @return entt::entity The new world item, a bomb's included.
  entt::entity create_world_item( Cmp::Position pos, const Sys::ItemKey &item, const std::string &sfx, size_t sprite_idx = 0, float zorder = 0.f,
                                  bool sting = true );

  //! @brief Replace an existing world item in place with another item type, keeping its position, UUID, etc.
  //! @note The Cmp::Inventory::WearLevel is reset if the new item wears, otherwise it is removed.
  //! @param entt The world item entity to swap. No op if it is not a valid world item.
  //! @param item Item identifier of the replacement item, e.g. "item.lightningrod.broken".
  //! @param sfx Sound effect to play on swap, if not empty.
  void swap_world_item( entt::entity entt, const Sys::ItemKey &item, const std::string &sfx = "" );

  //! @brief Create an explosive (bomb) world item.
  //! @param pos
  //! @param item
  //! @param zorder
  //! @return entt::entity The new bomb world item.
  entt::entity create_explosive( Cmp::Position pos, const Sys::ItemKey &item, float zorder );

private:
  //! @brief How many rings out from the source on_create_item_event() searches for a free cell.
  static constexpr int kItemDropSearchRadius = 3;

  //! @brief Positions occupied by entities that procgen/algorithmic code must not modify.
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;

  //! @brief NPC navmesh: walkable tiles and the NPCs on them
  PathFinding::SpatialHashGridWeakPtr m_npc_navmesh;

  //! @brief Ghost navmesh: the ghost NPCs on it
  PathFinding::SpatialHashGridWeakPtr m_ghost_navmesh;

  //! @brief Loot drops (Cmp::Loot)
  PathFinding::SpatialHashGridWeakPtr m_loot_sm;

  //! @brief Ground world items (see Scene::m_item_sm).
  PathFinding::SpatialHashGridWeakPtr m_item_sm;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_ITEMSYSTEM_HPP__
