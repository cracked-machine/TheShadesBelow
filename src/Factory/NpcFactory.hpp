#ifndef SRC_FACTORY_NPCFACTORY_HPP__
#define SRC_FACTORY_NPCFACTORY_HPP__

#include <Components/Position.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Systems/Stores/StoreKey.hpp>
#include <entt/fwd.hpp>

namespace Game::Sprites
{
class SpriteSheet;
} // namespace Game::Sprites

namespace Game::Cmp::Npc
{
class NPC;
} // namespace Game::Cmp::Npc

namespace Game::Factory::Npc
{

//! @brief The scene's navmeshes that an NPC can walk on. create_npc() picks one for each NPC (see Cmp::Npc::NavLayer).
//! Any of them may be unset in a scene that doesn't build it.
struct NavGrids
{
  //! @brief Obstacle-aware navmesh, used by most NPCs.
  PathFinding::SpatialHashGridWeakPtr blocked{};
  //! @brief Navmesh that ignores obstacles within the level boundaries.
  PathFinding::SpatialHashGridWeakPtr open{};
  //! @brief Navmesh that ignores plant segments.
  PathFinding::SpatialHashGridWeakPtr plant_permeable{};
  //! @brief Navmesh of the cells a scene restricts some NPCs to, e.g. village paths and building floors.
  PathFinding::SpatialHashGridWeakPtr paths_only{};
};

//! @brief Add the trait components read from npc.json (Cmp::Npc::MoveCompass, Cmp::Npc::GrassSlowdown,
//! Cmp::Npc::PlantDamage, Cmp::Npc::IgnoreDowsingRod, Cmp::Npc::Facing) to an NPC entity.
//! @param registry
//! @param npc_entity
//! @param npc_cmp The NPC's store entry.
void add_traits( entt::registry &registry, entt::entity npc_entity, const Cmp::Npc::NPC &npc_cmp );

//! @brief Set an NPC's Cmp::Npc::NavLayer to the navmesh for its type from `nav_grids`, or remove it if that navmesh
//! is unset. The NPC is not inserted into the navmesh: the caller does that.
//! @param registry
//! @param npc_entity An entity with a Cmp::Npc::NPC
//! @param nav_grids The scene's navmeshes.
void assign_nav_layer( entt::registry &registry, entt::entity npc_entity, const NavGrids &nav_grids );

//! @brief Turn `entt` into an NPC spawn container (e.g. bones pile), used to lazily spawn a real NPC later.
//! @param registry
//! @param entt Entity to attach the container components to.
//! @param pos_cmp
//! @param sprite_type
//! @param sprite_tile_idx
//! @param zorder
void create_npc_container( entt::registry &registry, entt::entity entt, Cmp::Position pos_cmp, Sys::SpriteKey sprite_type,
                           std::size_t sprite_tile_idx, float zorder );

//! @brief Remove the components added by create_npc_container(), without destroying the entity.
//! @param registry
//! @param npc_container_entity
//! @param reserved_sm If provided, un-reserves the container's position.
void destroy_npc_container( entt::registry &registry, entt::entity npc_container_entity,
                            const PathFinding::SpatialHashGridSharedPtr &reserved_sm = nullptr );

//! @brief Create a new NPC entity at `pos_cmp`. Returns the new entity.
//! @note Only NpcSystem may call this, as it keeps the NPC's navmesh in sync. Trigger an Events::CreateNpcEvent instead.
//! Hatching from a container does not remove the container: call destroy_npc_container() for that.
//! Does not apply the NPC's Cmp::SpawnAction to the player: the calling system does that.
//! @param registry
//! @param pos_cmp The spawn position. The size is replaced by the NPC sprite's size.
//! @param npc_type See npc.json
//! @param nav_grids The scene's navmeshes. The NPC gets the one for its type as its Cmp::Npc::NavLayer, or none if
//! that navmesh is unset. The NPC is not inserted into it: the caller does that.
//! @return entt::entity
entt::entity create_npc( entt::registry &registry, Cmp::Position pos_cmp, const Sys::NpcKey &npc_type, const NavGrids &nav_grids );

//! @brief Destroy an NPC entity.
//! @note Does not apply the NPC's Cmp::DestroyAction to the player: the calling system does that first.
//! @note Only NpcSystem may call this, as it keeps the NPC's navmesh in sync. Trigger an Events::DestroyNpcEvent instead.
//! @param registry
//! @param npc_entity
void destroy_npc( entt::registry &registry, entt::entity npc_entity );

//! @brief Remove the components of an NPC death animation (see NpcSystem), without destroying the entity.
//! @param registry
//! @param entity
void remove_npc_death_anim( entt::registry &registry, entt::entity entity );

//! @brief Emit a shockwave from an NPC (e.g. a priest) if its ShockwaveTimer has exceeded the configured frequency.
//! @param registry
//! @param npc_entt Entity carrying the Cmp::Npc::ShockwaveTimer and Cmp::Position.
//! @return true if a shockwave entity was created.
bool create_shockwave( entt::registry &registry, entt::entity npc_entt );

} // namespace Game::Factory::Npc

#endif // SRC_FACTORY_NPCFACTORY_HPP__
