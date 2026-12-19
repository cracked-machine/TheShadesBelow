#ifndef SRC_COMPONENTS_GRAVE_TRIPWIRE_HPP__
#define SRC_COMPONENTS_GRAVE_TRIPWIRE_HPP__

#include <SFML/System/Vector2.hpp>
#include <entt/entity/entity.hpp>

namespace Game::Cmp::Grave
{

//! @brief A trip wire strung between the centres of two nearby graves. When the player crosses it, it sets off a
//! grave bomb centred on its midpoint and is removed. See LevelGenerator::gen_grave_trip_wires() and
//! GraveSystem::update_trip_wires().
//! @note Its entity has no Cmp::Position (it is a line, not a cell), only this and a Cmp::ZOrderValue for drawing.
struct TripWire
{
  //! @brief World-space centre of the first grave.
  sf::Vector2f start;
  //! @brief World-space centre of the second grave.
  sf::Vector2f end;
  //! @brief The first grave's multiblock entity.
  entt::entity grave_a{ entt::null };
  //! @brief The second grave's multiblock entity.
  entt::entity grave_b{ entt::null };

  //! @brief World-space midpoint of the wire, where its explosion is centred.
  [[nodiscard]] sf::Vector2f midpoint() const { return ( start + end ) * 0.5f; }
};

} // namespace Game::Cmp::Grave

#endif // SRC_COMPONENTS_GRAVE_TRIPWIRE_HPP__
