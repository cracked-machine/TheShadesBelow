#ifndef SRC_EVENTS_DRKNOXFLEEEVENT_HPP__
#define SRC_EVENTS_DRKNOXFLEEEVENT_HPP__

#include <SFML/Graphics/Rect.hpp>

namespace Game::Events
{

//! @brief Notification that Dr Knox has been spotted in the village and is about to flee to the university.
//! @note Sent by Sys::DrKnoxSystem. See Sys::TooltipOverlaySystem.
struct DrKnoxFleeEvent
{
  //! @brief World bounds of Dr Knox, e.g. to place a tooltip above him
  sf::FloatRect knox_bounds;
};

} // namespace Game::Events

#endif // SRC_EVENTS_DRKNOXFLEEEVENT_HPP__
