#ifndef SRC_FACTORY_UNIVERSITYFACTORY_HPP__
#define SRC_FACTORY_UNIVERSITYFACTORY_HPP__

#include <PathFinding/SmartPointers.hpp>

#include <SFML/System/Vector2.hpp>
#include <Systems/Stores/StoreKey.hpp>
#include <entt/entity/fwd.hpp>

#include <cstddef>

//! @brief Create and destroy the entities of the university's generated building, and open and close its room doors.
//! @details Each room door (Cmp::University::RoomDoor) is its own entity, on top of the world tile at its cell, so
//!          destroying it leaves the floor alone. A closed door is a blocking obstacle drawn with its
//!          "sprite.university.door.<direction>" sprite, held in the reserved grid and missing from the generic NPC
//!          navmesh; an open one is neither, and has no sprite.
namespace Game::Factory::University
{

//! @brief Create a room door, open or closed, with a full Cmp::University::WearLevel.
//! @param cell The doorway cell, in grid cells.
//! @param tile The world tile entity at that cell.
//! @param sprite_key The spritesheet.json key.
//! @param open Whether the door starts open.
//! @param reserved_sm The scene's reserved grid: a closed door is added to it.
//! @return The door entity.
entt::entity create_door(
    entt::registry &reg, sf::Vector2i cell, entt::entity tile, const Sys::SpriteKey &sprite_key, bool open,
    const PathFinding::SpatialHashGridSharedPtr &reserved_sm
);

//! @brief Open a closed door: it stops being an obstacle, and its cell becomes walkable on the generic NPC navmesh.
//! @param npc_navmesh The generic NPC navmesh, may be null (e.g. during generation, before it is built).
void open_door(
    entt::registry &reg, entt::entity door, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh
);

//! @brief Close an open door: it becomes a blocking obstacle, and its cell is taken off the generic NPC navmesh.
//! @param npc_navmesh The generic NPC navmesh, may be null (e.g. during generation, before it is built).
void close_door(
    entt::registry &reg, entt::entity door, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh
);

//! @brief Destroy a door, open or closed, leaving its doorway open for good.
//! @param npc_navmesh The generic NPC navmesh, may be null.
void destroy_door(
    entt::registry &reg, entt::entity door, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh
);

//! @brief Destroy the whole generated building: every room door (see destroy_door()), corridor block
//!        (Cmp::University::CorridorBlock), room (Cmp::University::Room) and objective room
//!        (Cmp::University::ObjectiveRoom). The world tiles and walls under them are left alone.
//! @param reserved_sm The scene's reserved grid: closed doors are taken off it.
void destroy_building( entt::registry &reg, const PathFinding::SpatialHashGridSharedPtr &reserved_sm );

} // namespace Game::Factory::University

#endif // SRC_FACTORY_UNIVERSITYFACTORY_HPP__
