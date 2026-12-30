#ifndef SRC_UTILS_UNIVERSITY_HPP__
#define SRC_UTILS_UNIVERSITY_HPP__

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>
#include <entt/entity/fwd.hpp>

// clang-format off
namespace Game::PathFinding { class SpatialHashGrid; }
namespace Game::Cmp::University { struct Apparatus; }
// clang-format on

//! @brief Queries of the university building, through the scene's building grid: a Sys::ProcGen::UniversityBuildingGenerator
//!        grid holding every structure (Cmp::University::CorridorBlock, Cmp::University::Room,
//!        Cmp::University::ObjectiveRoom, Cmp::University::SecretPassage) and wall (Cmp::University::Wall, Cmp::University::WallCap, Cmp::Wall) entity at its
//!        cells. A cap is held at its Position, its wall's cell, not the cell it is drawn over.
namespace Game::Utils::University
{

//! @brief The structure at a cell: its Cmp::University::CorridorBlock, Cmp::University::Room,
//!        Cmp::University::ObjectiveRoom or Cmp::University::SecretPassage entity. A secret passage's door cells belong to
//!        the passage, open or closed.
//! @return The entity, or entt::null for any other wall, a doorway between generated rooms, or empty space.
[[nodiscard]] entt::entity structure_at( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell );

//! @brief The structure whose floor a cell is: structure_at(), but a doorway's cells belong to its room. A doorway
//!        between two generated rooms (Cmp::University::Room) belongs to the one with the lower id, the one that opened
//!        it; one of a scene-authored room (Cmp::University::ObjectiveRoom) to that room.
//! @return The entity, or entt::null for a wall or empty space.
[[nodiscard]] entt::entity floor_structure_at( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell );

//! @brief Whether a structure is shown and hidden together with every other one like it, rather than on its own: the
//!        corridors fade as one, each room on its own.
//! @param structure A structure entity, see structure_at().
[[nodiscard]] bool fades_together( const entt::registry &reg, entt::entity structure );

//! @brief Whether a wall cap (Cmp::University::WallCap) is drawn over a cell: one held in the building grid at the cell
//!        below, its wall's cell.
[[nodiscard]] bool has_cap_at( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell );

//! @brief Whether a cell holds a wall from the scene data (Cmp::Wall), e.g. the map boundary.
[[nodiscard]] bool is_scene_wall_at( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell );

//! @brief Whether a cell is open with no structure: a doorway (or empty space), i.e. structure_at() is entt::null and
//!        the cell holds no wall (Cmp::University::Wall, Cmp::Wall).
[[nodiscard]] bool is_doorway_at( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell );

//! @brief Whether a cell is inside a scene-authored room (Cmp::University::ObjectiveRoom) or one of its doorways.
[[nodiscard]] bool is_objective_at( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell );

//! @brief The closed university room door (Cmp::University::RoomDoor) in the grid cell holding `px`, if any.
//! @param px A world position, in pixels.
//! @return The door entity, or entt::null if there is none or it is open.
[[nodiscard]] entt::entity closed_room_door_at( const entt::registry &reg, sf::Vector2f px );

//! @brief Whether a cell is inside a corridor (Cmp::University::CorridorBlock).
[[nodiscard]] bool is_corridor( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell );

//! @brief Whether a cell is floored as corridor: it is inside a corridor (see is_corridor()), or in a doorway of a room
//!        (Cmp::University::Room, Cmp::University::ObjectiveRoom) that opens onto a corridor. A doorway between two
//!        rooms is floored as room.
[[nodiscard]] bool is_corridor_floor( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell );

//! @brief Whether a cell is floored as a secret passage (Cmp::University::SecretPassage): its interior, and its door
//!        cells, so the floor shows once a door is opened.
[[nodiscard]] bool is_secret_passage_floor( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell );

//! @brief Whether `rect` overlaps the room (Cmp::University::Room) an apparatus stands in: everyone there is struck by
//!        its lightning.
//! @param rect World-space bounds, e.g. the player's or an NPC's position.
//! @return false if the apparatus has no room.
[[nodiscard]] bool in_apparatus_room( const entt::registry &reg, const Cmp::University::Apparatus &apparatus, const sf::FloatRect &rect );

} // namespace Game::Utils::University

#endif // SRC_UTILS_UNIVERSITY_HPP__
