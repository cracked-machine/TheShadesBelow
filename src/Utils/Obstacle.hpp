#ifndef SRC_UTILS_OBSTACLE_HPP__
#define SRC_UTILS_OBSTACLE_HPP__

#include <SFML/Graphics/Rect.hpp>
#include <entt/entity/fwd.hpp>

// clang-format off
namespace Game::PathFinding { class SpatialHashGrid; }
// clang-format on

//! @brief Queries of obstacle caps (Cmp::ObstacleCap). A cap shares its obstacle's Position and is only drawn one cell
//!        higher, so these answer where it appears on screen.
namespace Game::Utils::Obstacle
{

//! @brief Where a cap is drawn: its Position moved by Cmp::ObstacleCap::kRenderOffset, i.e. the cell above its obstacle.
//! @param cap_pos The cap's Position (the same as its obstacle's).
[[nodiscard]] sf::FloatRect cap_drawn_rect( const sf::FloatRect &cap_pos );

//! @brief Whether a drawn, enabled cap covers any part of `rect`, so something placed there would be hidden behind it.
//! @param grid A spatial grid that holds the caps at their Position, e.g. the reserved grid or level-generation claims.
//! @param rect The area to test, in world pixels.
[[nodiscard]] bool is_under_cap( const entt::registry &reg, const PathFinding::SpatialHashGrid &grid, const sf::FloatRect &rect );

//! @brief As is_under_cap(), but scans every cap instead of a grid. For after level generation, when caps may have moved
//!        with their pushed blocks.
//! @param rect The area to test, in world pixels.
[[nodiscard]] bool is_under_cap( const entt::registry &reg, const sf::FloatRect &rect );

} // namespace Game::Utils::Obstacle

#endif // SRC_UTILS_OBSTACLE_HPP__
