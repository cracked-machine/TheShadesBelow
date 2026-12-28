#ifndef SRC_FACTORY_UNIVERSITYDOORFACTORY_HPP__
#define SRC_FACTORY_UNIVERSITYDOORFACTORY_HPP__

#include <PathFinding/SmartPointers.hpp>

#include <SFML/System/Vector2.hpp>
#include <Systems/Stores/StoreKey.hpp>
#include <entt/entity/fwd.hpp>

#include <cstddef>

//! @brief Create, open, close and destroy the doors of the university's generated rooms (Cmp::University::RoomDoor).
//! @details Each door is its own entity, on top of the world tile at its cell, so destroying it leaves the floor alone. A
//!          closed door is a blocking obstacle drawn with "sprite.university.door", held in the reserved grid and missing
//!          from the generic NPC navmesh; an open one is neither, and has no sprite.
namespace Game::Factory::UniversityDoor
{

//! @brief Create a room door, open or closed, with a full Cmp::University::WearLevel.
//! @param cell The doorway cell, in grid cells.
//! @param tile The world tile entity at that cell.
//! @param sprite_key The spritesheet.json key.
//! @param open Whether the door starts open.
//! @param reserved_sm The scene's reserved grid: a closed door is added to it.
//! @return The door entity.
entt::entity create(
    entt::registry &reg, sf::Vector2i cell, entt::entity tile, const Sys::SpriteKey &sprite_key, bool open,
    const PathFinding::SpatialHashGridSharedPtr &reserved_sm
);

//! @brief Open a closed door: it stops being an obstacle, and its cell becomes walkable on the generic NPC navmesh.
//! @param npc_navmesh The generic NPC navmesh, may be null (e.g. during generation, before it is built).
void open(
    entt::registry &reg, entt::entity door, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh
);

//! @brief Close an open door: it becomes a blocking obstacle, and its cell is taken off the generic NPC navmesh.
//! @param npc_navmesh The generic NPC navmesh, may be null (e.g. during generation, before it is built).
void close(
    entt::registry &reg, entt::entity door, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh
);

//! @brief Destroy a door, open or closed, leaving its doorway open for good.
//! @param npc_navmesh The generic NPC navmesh, may be null.
void destroy(
    entt::registry &reg, entt::entity door, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh
);

} // namespace Game::Factory::UniversityDoor

#endif // SRC_FACTORY_UNIVERSITYDOORFACTORY_HPP__
