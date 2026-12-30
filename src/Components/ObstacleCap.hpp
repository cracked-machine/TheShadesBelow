#ifndef SRC_COMPONENTS_OBSTACLECAP_HPP__
#define SRC_COMPONENTS_OBSTACLECAP_HPP__

#include <SFML/System/Vector2.hpp>
#include <Utils/Constants.hpp>

namespace Game::Cmp
{

//! @brief Marks the entity as the "cap" sprite of an Obstacle entity (tied together by a shared Cmp::UUID). Caps have
//! no Obstacle component of their own.
//! @details A cap shares its obstacle's Cmp::Position, so logically the obstacle is one thing in one cell. Its
//! Cmp::AbsoluteRenderOffset (kRenderOffset) draws it in the cell above, purely cosmetically. Use
//! Utils::Obstacle::cap_drawn_rect() for where it appears, and Utils::Obstacle::is_under_cap() for cells it draws over.
struct ObstacleCap
{
  //! @brief Where a cap is drawn relative to its Position: one cell up, over the cell above its obstacle.
  static constexpr sf::Vector2f kRenderOffset{ 0.f, -Constants::kGridSizePxF.y };

  //! @brief Whether this cap is currently active/rendered.
  bool m_enabled{ true };
};

} // namespace Game::Cmp

#endif // SRC_COMPONENTS_OBSTACLECAP_HPP__
