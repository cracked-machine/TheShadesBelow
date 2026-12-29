#ifndef SRC_FACTORY_UNIVERSITYFACTORY_HPP__
#define SRC_FACTORY_UNIVERSITYFACTORY_HPP__

#include <PathFinding/SmartPointers.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>
#include <Systems/Stores/StoreKey.hpp>
#include <entt/entity/fwd.hpp>

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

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

//! @brief Destroy a desk made by create_desk(): destroy its decoration, if any, and turn its tile back into plain floor.
//!        The tile leaves the reserved grid and joins the generic NPC navmesh. Does nothing if `desk` is not a desk.
//! @param desk The desk (tile) entity.
//! @param reserved_sm The scene's reserved grid: the desk is taken off it.
//! @param npc_navmesh The generic NPC navmesh, may be null: the desk's cell is added to it.
void destroy_desk(
    entt::registry &reg, entt::entity desk, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh
);

//! @brief The spritesheet.json key of a TNT barrel.
inline constexpr std::string_view kTntBarrelSprite{ "sprite.university.tntbarrel" };

//! @brief The spritesheet.json key of a passage key chest: the same chest as an admin office's lever-line chest.
inline constexpr std::string_view kPassageKeyChestSprite{ "sprite.university.chest" };

//! @brief Turn a world tile into a blocking TNT barrel (Cmp::University::TntBarrel), drawn with kTntBarrelSprite, and add
//!        it to the reserved grid.
//! @param tile The world tile entity at the barrel's cell.
//! @param reserved_sm The scene's reserved grid: the barrel is added to it.
//! @return The barrel (tile) entity.
entt::entity create_tnt_barrel( entt::registry &reg, entt::entity tile, const PathFinding::SpatialHashGridSharedPtr &reserved_sm );

//! @brief Turn a world tile into a blocking passage key chest (Cmp::University::PassageKeyChest), drawn with
//!        kPassageKeyChestSprite, and add it to the reserved grid.
//! @param tile The world tile entity at the chest's cell.
//! @param reserved_sm The scene's reserved grid: the chest is added to it.
//! @return The chest (tile) entity.
entt::entity create_passage_key_chest( entt::registry &reg, entt::entity tile, const PathFinding::SpatialHashGridSharedPtr &reserved_sm );

//! @brief Destroy a TNT barrel or passage key chest made by create_tnt_barrel() or create_passage_key_chest(), turning its
//!        tile back into plain floor that joins the NPC navmeshes. It keeps its Cmp::University::TntBarrel or
//!        Cmp::University::PassageKeyChest, marked opened. Does nothing for any other entity.
//! @param tile The barrel or chest (tile) entity.
//! @param reserved_sm The scene's reserved grid: the tile is taken off it.
//! @param npc_navmesh The generic NPC navmesh, may be null: the tile is added to it.
//! @param watchman_navmesh The Watchmen's navmesh, may be null: the tile is added to it.
void destroy_storage(
    entt::registry &reg, entt::entity tile, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &watchman_navmesh
);

//! @brief The walls already built for one end of a secret passage, see create_secret_passage().
struct SecretPassageEnd
{
  //! @brief The end's door cells, in grid cells.
  sf::IntRect cells;
  //! @brief The door (wall main) entities, built with the "sprite.university.building.secret" sprites.
  std::vector<entt::entity> doors;
};

//! @brief Create a secret passage (Cmp::University::SecretPassage) over walls already built, and tag each door with a
//!        Cmp::University::SecretPassageDoor. The caller adds the passage to the building grid.
//! @param interior The passage floor between the ends, in grid cells.
//! @param ends The two ends: the north or west one first.
//! @return The passage entity.
entt::entity create_secret_passage( entt::registry &reg, const sf::IntRect &interior, const std::array<SecretPassageEnd, 2> &ends );

//! @brief The scene grids open_secret_end() keeps in step.
struct SecretPassageGrids
{
  //! @brief The scene's reserved grid: the doors and their caps are taken off it.
  PathFinding::SpatialHashGridSharedPtr reserved_sm;
  //! @brief The generic NPC navmesh, may be null: the door cells are added to it.
  PathFinding::SpatialHashGridSharedPtr npc_navmesh;
  //! @brief The Watchmen's navmesh, may be null: the door cells are added to it.
  PathFinding::SpatialHashGridSharedPtr watchman_navmesh;
  //! @brief The building grid, may be null: the door caps are taken off it.
  PathFinding::SpatialHashGridSharedPtr building_sm;
};

//! @brief Open one end of a secret passage, if it is closed: each door's cracks and cap are destroyed, and its tile
//!        becomes plain floor (no longer an obstacle, a wall or a Cmp::University::SecretPassageDoor) that joins the NPC
//!        navmeshes.
//! @param passage The Cmp::University::SecretPassage entity.
//! @param end Index of the end in SecretPassage::ends.
void open_secret_end( entt::registry &reg, entt::entity passage, std::size_t end, const SecretPassageGrids &grids );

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

//! @brief Destroy an apparatus: its root, its overlay if any, and its segments (taking them off the reserved grid).
//! @param reserved_sm The scene's reserved grid.
void destroy_apparatus( entt::registry &reg, entt::entity apparatus, const PathFinding::SpatialHashGridSharedPtr &reserved_sm );

//! @brief Destroy the whole generated building: every room door (see destroy_door()), corridor block
//!        (Cmp::University::CorridorBlock), room (Cmp::University::Room), objective room
//!        (Cmp::University::ObjectiveRoom), secret passage (Cmp::University::SecretPassage), desk decoration
//!        (Cmp::University::DeskDecoration) and apparatus (see destroy_apparatus()). The world tiles and walls under them,
//!        desks and storage included, are left alone.
//! @param reserved_sm The scene's reserved grid: closed doors are taken off it.
void destroy_building( entt::registry &reg, const PathFinding::SpatialHashGridSharedPtr &reserved_sm );

} // namespace Game::Factory::University

#endif // SRC_FACTORY_UNIVERSITYFACTORY_HPP__
