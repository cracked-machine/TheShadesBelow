#ifndef SRC_EVENTS_DRKNOXCONFRONTEDEVENT_HPP__
#define SRC_EVENTS_DRKNOXCONFRONTEDEVENT_HPP__

#include <SFML/Graphics/Rect.hpp>

namespace Game::Events
{

//! @brief Notification that the player has cornered Dr Knox in the university's final room.
//! @note Sent by Sys::DrKnoxSystem. See Sys::TooltipOverlaySystem.
struct DrKnoxConfrontedEvent
{
  //! @brief World bounds of Dr Knox, e.g. to place a tooltip above him
  sf::FloatRect knox_bounds;
};

} // namespace Game::Events

#endif // SRC_EVENTS_DRKNOXCONFRONTEDEVENT_HPP__
