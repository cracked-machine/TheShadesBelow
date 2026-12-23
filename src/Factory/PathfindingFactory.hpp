#ifndef SRC_FACTORY_PATHFINDINGFACTORY_HPP__
#define SRC_FACTORY_PATHFINDINGFACTORY_HPP__

#include <PathFinding/SmartPointers.hpp>

#include <functional>

namespace Game::Factory::Pathfinding
{

//! @brief Decides whether a NpcNoPathFinding entity blocks a given navmesh variant.
//! Return false to let this navmesh's users pass through that blocker (e.g. ghosts
//! through plant segments, or future NPC types blocked only by specific plant types).
using NpcBlockerFilter = std::function<bool( entt::entity )>;

//! @brief Build the navmesh used by regular NPC pathfinding: every world position, minus any tile tagged
//! Cmp::Npc::NoPathFinding.
//! @param reg
//! @return The new navmesh.
PathFinding::SpatialHashGridSharedPtr create_npc_navmesh( entt::registry &reg );

//! @brief Build the navmesh used by ghost pathfinding: every world position, minus any tile tagged
//! Cmp::Npc::NoPathFinding.
//! @param reg
//! @return The new navmesh.
PathFinding::SpatialHashGridSharedPtr create_ghost_navmesh( entt::registry &reg );

//! @brief Build the navmesh used by player movement collision: only tiles tagged Cmp::Player::NoPath.
//! @param reg
//! @return The new navmesh.
PathFinding::SpatialHashGridSharedPtr create_player_navmesh( entt::registry &reg );

//! @brief Build a navmesh containing every world position, with no blockers applied.
//! @param reg
//! @return The new navmesh.
PathFinding::SpatialHashGridSharedPtr create_open_navmesh( entt::registry &reg );

//! @brief Build the village Watchman navmesh: only the village path cells (Cmp::Village::Path, doorways included) and
//!        building interior floors (Cmp::Village::Building::Floor), minus any cell holding a Cmp::Npc::NoPathFinding.
//! @param reg
//! @return The new navmesh.
PathFinding::SpatialHashGridSharedPtr create_village_watchman_navmesh( entt::registry &reg );

//! @brief Build the university Watchman navmesh: as create_npc_navmesh(), minus every cell of the scene's authored rooms and
//!        their doorways (Utils::University::is_objective_at()), so Watchmen never walk into them, plus every room door's cell
//!        (Cmp::University::RoomDoor), closed ones included: a Watchman's route may lead through a closed door, where it
//!        stops and knocks it down (Utils::Npc::pathfind_toward(), Sys::UniversityRoomDoorSystem).
//! @note Call after Sys::ProcGen::UniversityBuildingGenerator::generate(), which fills the building grid.
//! @param reg
//! @param building_sm The scene's university building grid, see Sys::ProcGen::UniversityBuildingGenerator::init().
//! @return The new navmesh.
PathFinding::SpatialHashGridSharedPtr create_university_watchman_navmesh( entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm );

//! @brief Build the world-tile lookup grid: every Cmp::WorldTile entity, one bucket per map cell.
//! @note Call straight after LevelGenerator::build_scene_from_data(), while only the world tiles exist.
//! Used only to find "the world tile at this cell" without scanning the registry - see Scene::m_world_tile_sm.
//! @param reg
//! @return The new grid.
PathFinding::SpatialHashGridSharedPtr create_world_tile_grid( entt::registry &reg );

//! @brief Build the grid of loot drops (Cmp::Loot) used to find free spawn/drop cells.
//! @note Loot dropped afterwards is kept in sync by Factory::Loot::create_loot_drop() / destroy_loot_drop().
//! @param reg
//! @return The new grid.
PathFinding::SpatialHashGridSharedPtr create_loot_grid( entt::registry &reg );

//! @brief Clears and repopulates an existing grid in place with every entity eligible for
//! RenderGameSystem::queue_positioned()'s grid fast path - see
//! create_render_position_grid()'s docs for exactly which entities and why.
//! @note Reuses the same PathFinding::SpatialHashGrid object rather than replacing it, specifically so
//! a periodic re-populate (e.g. GraveyardScene's kRenderPositionGridRebuildInterval) doesn't invalidate
//! any weak_ptr another system (e.g. InventorySystem) is already holding to it.
//! @param reg
//! @param render_position_grid The grid to clear and repopulate.
void populate_render_position_grid( entt::registry &reg, PathFinding::SpatialHashGrid &render_position_grid );

//! @brief Build the spatial index RenderGameSystem::queue_positioned() queries: every entity with
//! Cmp::Position + Cmp::AnimData + Cmp::ZOrderValue that is static once created (obstacles, plants, loot,
//! multiblock segments, etc.), excluding Sys::RenderPass::Movers (scanned separately every frame) and
//! Sys::RenderPass::MultiBlockRoots (which get their own dedicated pass).
//! @note Call this once, after level generation has finished creating all static content (mirroring
//! create_npc_navmesh() et al.) - it only captures what already exists in `reg` at the time it runs.
//! Anything created afterwards at runtime (loot drops, bombs, footstep decals, dug/replanted
//! obstacles/plants, ...) needs its own insert()/remove() calls at the relevant factory/system code
//! wherever it's created or destroyed, matching the same exclude lists - or gets picked up eventually by
//! a periodic populate_render_position_grid() call.
//! @param reg
//! @return The new grid.
PathFinding::SpatialHashGridSharedPtr create_render_position_grid( entt::registry &reg );

} // namespace Game::Factory::Pathfinding

#endif // SRC_FACTORY_PATHFINDINGFACTORY_HPP__
