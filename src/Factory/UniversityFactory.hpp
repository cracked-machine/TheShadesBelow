#ifndef SRC_FACTORY_UNIVERSITYFACTORY_HPP__
#define SRC_FACTORY_UNIVERSITYFACTORY_HPP__

#include <PathFinding/SmartPointers.hpp>

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <Systems/Stores/StoreKey.hpp>
#include <entt/entity/fwd.hpp>

#include <cstddef>
#include <optional>
#include <string_view>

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

//! @brief A desk decoration: the sprite (e.g. "sprite.university.decoration.books") and its index.
struct DeskDecoration
{
  //! @brief The spritesheet.json key.
  Sys::SpriteKey sprite_key;
  //! @brief Index into the sprite sheet's "sprite_indices".
  std::size_t sprite_idx{ 0 };
};

//! @brief The spritesheet.json key of a desk.
inline constexpr std::string_view kDeskSprite{ "sprite.university.furniture.desk" };

//! @brief Turn a world tile into a blocking desk (Cmp::University::Desk) and add it to the reserved grid. If given, its
//!        decoration is a separate, non-blocking entity (Cmp::University::DeskDecoration) drawn over it in the same cell.
//!        Both are drawn shifted by their sprite sheet's "render_offset".
//! @param tile The world tile entity at the desk's cell.
//! @param desk_idx Index into kDeskSprite's "sprite_indices".
//! @param decoration What stands on the desk, if anything.
//! @param reserved_sm The scene's reserved grid: the desk is added to it.
//! @return The desk (tile) entity.
entt::entity create_desk(
    entt::registry &reg, entt::entity tile, std::size_t desk_idx, const std::optional<DeskDecoration> &decoration,
    const PathFinding::SpatialHashGridSharedPtr &reserved_sm
);

//! @brief Create an apparatus (Cmp::University::Apparatus, see res/json/apparatus.json): a blocking multiblock
//!        (Cmp::University::ApparatusMultiBlock with a Cmp::University::ApparatusSegment per cell) drawn with its
//!        sprite, idle and with no lever yet. Unless its sprite sheet sets a z-order, it is drawn by its bottom row, so
//!        the player passes behind the rows above.
//! @param type Its apparatus.json key.
//! @param cell Its top-left cell, in grid cells.
//! @param room The Cmp::University::Room entity it stands in.
//! @param reserved_sm The scene's reserved grid: its cells are added to it.
//! @param world_tile_sm The scene's world tile grid, to find the tiles under it.
//! @return The root entity.
entt::entity create_apparatus(
    entt::registry &reg, const Sys::ApparatusKey &type, sf::Vector2i cell, entt::entity room,
    const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &world_tile_sm
);

//! @brief Release a cell of grave damp for a running apparatus: a Cmp::GraveDampCell (drawn by Sprites::GraveDampShader)
//!        tagged Cmp::University::ApparatusDamp.
//! @param apparatus The Cmp::University::Apparatus root entity releasing it.
//! @param cell The grid cell it covers.
//! @param lifetime How long it lives: it thins out over the last Sprites::GraveDampShader::kFadeOut of it.
//! @return The cell entity.
entt::entity add_apparatus_damp( entt::registry &reg, entt::entity apparatus, sf::Vector2i cell, sf::Time lifetime );

//! @brief Destroy every grave damp cell an apparatus released (see add_apparatus_damp()).
void destroy_apparatus_damp( entt::registry &reg, entt::entity apparatus );

//! @brief Destroy an apparatus: its root, its overlay if any, its grave damp (see destroy_apparatus_damp()), and its
//!        segments (taking them off the reserved grid).
//! @param reserved_sm The scene's reserved grid.
void destroy_apparatus( entt::registry &reg, entt::entity apparatus, const PathFinding::SpatialHashGridSharedPtr &reserved_sm );

//! @brief Destroy the whole generated building: every room door (see destroy_door()), corridor block
//!        (Cmp::University::CorridorBlock), room (Cmp::University::Room), objective room
//!        (Cmp::University::ObjectiveRoom), desk decoration (Cmp::University::DeskDecoration) and apparatus (see
//!        destroy_apparatus()). The world tiles and walls under them, desks included, are left alone.
//! @param reserved_sm The scene's reserved grid: closed doors are taken off it.
void destroy_building( entt::registry &reg, const PathFinding::SpatialHashGridSharedPtr &reserved_sm );

} // namespace Game::Factory::University

#endif // SRC_FACTORY_UNIVERSITYFACTORY_HPP__
