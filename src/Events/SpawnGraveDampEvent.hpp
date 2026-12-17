#ifndef SRC_EVENTS_SPAWNGRAVEDAMPEVENT_HPP__
#define SRC_EVENTS_SPAWNGRAVEDAMPEVENT_HPP__

#include <SFML/Graphics/Rect.hpp>

namespace Game::Events
{

//! @brief Release a cloud of GraveDamp over an area, e.g. an opened grave's footprint.
//! @note Consumed by Sys::GraveDampSystem, which seeds one Cmp::GraveDampCell per grid cell of the area and lets it spread.
struct SpawnGraveDampEvent
{
  //! @brief Construct a new SpawnGraveDampEvent object
  //! @param area World-space pixel rect the cloud starts over.
  explicit SpawnGraveDampEvent( sf::FloatRect area )
      : m_area( area )
  {
  }

  //! @brief World-space pixel rect the cloud starts over.
  sf::FloatRect m_area;
};

} // namespace Game::Events

#endif // SRC_EVENTS_SPAWNGRAVEDAMPEVENT_HPP__
