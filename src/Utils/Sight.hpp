#ifndef SRC_UTILS_SIGHT_HPP__
#define SRC_UTILS_SIGHT_HPP__

#include <SFML/Graphics/Rect.hpp>
#include <entt/entity/fwd.hpp>

#include <vector>

namespace Game::Utils::Sight
{

//! @brief The rects of every wall a Watchman's searchlight beam can't pass: scene walls (Cmp::Wall), village
//! building walls (Cmp::Village::Building::m_wall_entities) and university building walls (Cmp::University::Wall). Other obstacles and multiblocks
//! don't block the beam.
//! @note Shared by Sys::WatchmanSystem (detection) and Sprites::NightStaticShader (the drawn beam) so they agree.
//! @param reg The entt registry
//! @return One rect per wall, each exactly one grid cell
[[nodiscard]] std::vector<sf::FloatRect> collect_blockers( entt::registry &reg );

//! @brief The rects of every village building wall cap (Cmp::Village::Building::m_cap_entities) and university wall cap
//! (Cmp::University::WallCap). Caps don't block the
//! beam, but it must not be drawn over them.
//! @param reg The entt registry
//! @return One rect per cap, where it is drawn (the cell above its wall), each exactly one grid cell. Caps of destroyed
//!         walls are left out.
[[nodiscard]] std::vector<sf::FloatRect> collect_caps( entt::registry &reg );

} // namespace Game::Utils::Sight

#endif // SRC_UTILS_SIGHT_HPP__
