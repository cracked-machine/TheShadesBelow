#ifndef SRC_FACTORY_OBSTACLEFACTORY_HPP__
#define SRC_FACTORY_OBSTACLEFACTORY_HPP__

#include <Components/Position.hpp>
#include <Components/UUID.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <entt/fwd.hpp>
#include <unordered_map>
#include <utility>

// clang-format off
namespace Game::Sprites { class SpriteSheet; }
namespace Game::PathFinding { class SpatialHashGrid; }
// clang-format on

namespace Game::Factory::Obstacle
{

//! @brief Create a bare, grid-sized world position entity that other factories can attach obstacles/sprites to.
//! @param registry
//! @param pos
//! @return The new entity.
entt::entity create_world_pos( entt::registry &registry, const sf::Vector2f &pos );

//! @brief Create an obstacle WITHOUT sprite for procedural generation algorithm.
//! @param registry
//! @param entity
//! @param reserved_sm If provided, skips placement when the position is already reserved (O(1) check).
//! @return true if the obstacle was placed, false if blocked by the reserved navmesh.
bool add_obstacle( entt::registry &registry, entt::entity entity, const PathFinding::SpatialHashGrid *reserved_sm = nullptr );

//! @brief Create the cap entity of an obstacle: at the obstacle's own Position (so it never claims a cell of its own),
//!        drawn one cell higher by Cmp::ObstacleCap::kRenderOffset. It takes the obstacle's Cmp::UUID, which ties the two.
//! @param registry
//! @param main_entt The decorated obstacle, with a Cmp::Position and a Cmp::UUID.
//! @param ss_cap The cap sprite.
//! @param sprite_tile_idx The cap sprite index.
//! @param zorder The cap's zorder, see cap_zorder_over_walls().
//! @param grid If provided, the cap is inserted at its Position, alongside its obstacle, so Utils::Obstacle::is_under_cap()
//!        can find it.
//! @return The new cap entity.
entt::entity add_cap( entt::registry &registry, entt::entity main_entt, const Sprites::SpriteSheet &ss_cap, std::size_t sprite_tile_idx,
                      float zorder, PathFinding::SpatialHashGrid *grid = nullptr );

//! @brief Zorder for an obstacle cap that keeps it visible over a Cmp::Wall sprite occupying the cell the cap is drawn in
//!        (the cell above the obstacle).
//! @note Unchanged when no wall sprite is in that cell, or when the main block itself sits under a wall sprite
//! (the block is hidden, so its cap must stay hidden too).
//! @param registry
//! @param reserved_sm Reserved grid; wall sprites are always inserted into it by the level generator.
//! @param main_pos The obstacle's main block position.
//! @param default_zorder The cap's normal zorder.
//! @return The zorder to give the cap.
float cap_zorder_over_walls( const entt::registry &registry, const PathFinding::SpatialHashGrid *reserved_sm, const Cmp::Position &main_pos,
                             float default_zorder );

//! @brief Turn a world tile into a blocking building wall ("main" sprite) and create its cap (see add_cap()), drawn
//!        over any wall in the cell above. Wall and cap share a Cmp::UUID and are both inserted into reserved_sm.
//! @note Shared by the village and university building generators.
//! @param registry
//! @param reserved_sm Scene reserved grid; may be null.
//! @param main_entt The world tile entity (with a Cmp::Position) that becomes the wall.
//! @param ss_main The wall sprite (index 0 is used).
//! @param ss_cap The cap sprite (index 0 is used).
//! @return The wall entity (main_entt) and the new cap entity.
std::pair<entt::entity, entt::entity> add_building_wall( entt::registry &registry, PathFinding::SpatialHashGrid *reserved_sm, entt::entity main_entt,
                                                         const Sprites::SpriteSheet &ss_main, const Sprites::SpriteSheet &ss_cap );

//! @brief Create an obstacle WITH sprite for final level gen pass
//! @param registry
//! @param entity
//! @param pos_cmp
//! @param ms
//! @param sprite_tile_idx
//! @param zorder
//! @param blocking
//! @param reserved_sm If provided, skips decoration when the position is already reserved (O(1) check).
void decorate_obstacle( entt::registry &registry, entt::entity entity, Cmp::Position pos_cmp, const Sprites::SpriteSheet &ms,
                        std::size_t sprite_tile_idx, float zorder = 0, bool blocking = true,
                        const PathFinding::SpatialHashGrid *reserved_sm = nullptr );

//! @brief Whether remove_obstacle() should also destroy the matching cap entity (tied by UUID).
enum class DeleteExtras : bool {
  //! @brief Do not delete the matching cap entity.
  No = false,
  //! @brief Also delete the matching cap entity.
  Yes = true
};

//! @brief Remove the obstacle component from the entity
//! @param registry
//! @param obstacle_entity
//! @param delete_extras Delete any extra obstacles entitys found (doesn't delete the search_entt)
//! @param reserved_sm If provided, un-reserves the obstacle and, when delete_extras is Yes, its destroyed cap.
void remove_obstacle( entt::registry &reg, entt::entity search_entt, DeleteExtras delete_extras = DeleteExtras::No,
                      const PathFinding::SpatialHashGridSharedPtr &reserved_sm = nullptr );

//! @brief Map of obstacle UUID to its cap entity, built ahead of time for O(1) lookup during removal.
using UUIDEntityMap = std::unordered_map<Cmp::UUID, entt::entity>;

//! @brief Remove the obstacle component from the entity, using `uuid_map` for an O(1) cap entity lookup.
//! @param reg
//! @param search_entt
//! @param delete_extras Delete any extra obstacle entities found (doesn't delete `search_entt`).
//! @param uuid_map Map of UUID to cap entity, built ahead of time to avoid a full registry scan per call.
//! @param reserved_sm If provided, un-reserves the obstacle and, when delete_extras is Yes, its destroyed cap.
void remove_obstacle( entt::registry &reg, entt::entity search_entt, DeleteExtras delete_extras, const UUIDEntityMap &uuid_map,
                      const PathFinding::SpatialHashGridSharedPtr &reserved_sm = nullptr );

//! @brief The effects of a dig hit that doesn't break an obstacle: a few fractal cracks (Cmp::ObstacleCrack, tied to the
//!        obstacle by its UUID) spread around it, each with a small burst of dig particles. Each new crack keeps away
//!        from the obstacle's earlier ones.
//! @param obstacle_pos The obstacle's position.
//! @param uuid The obstacle's UUID, which its cracks take.
void add_dig_hit_effects( entt::registry &reg, const Cmp::Position &obstacle_pos, const Cmp::UUID &uuid );

//! @brief The effects of the dig hit that breaks an obstacle: a large burst of dig particles.
//! @param obstacle_pos The obstacle's position.
void add_dig_break_effects( entt::registry &reg, const Cmp::Position &obstacle_pos );

//! @brief Destroy the cracks add_dig_hit_effects() left on an obstacle.
//! @param uuid The obstacle's UUID.
void remove_dig_cracks( entt::registry &reg, const Cmp::UUID &uuid );

} // namespace Game::Factory::Obstacle

#endif // SRC_FACTORY_OBSTACLEFACTORY_HPP__
