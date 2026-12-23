#ifndef SRC_EVENTS_UNIVERSITYDOORLOCKEDEVENT_HPP__
#define SRC_EVENTS_UNIVERSITYDOORLOCKEDEVENT_HPP__

#include <SFML/Graphics/Rect.hpp>

namespace Game::Events
{

//! @brief Notification that the player tried the university's central door (Cmp::University::ObjectiveDoor) while it is locked.
//! @note Sent by Sys::UniversityLeverSystem. See Sys::TooltipOverlaySystem.
struct UniversityDoorLockedEvent
{
  //! @brief World bounds of the door, e.g. to place a tooltip above it
  sf::FloatRect door_bounds;
};

} // namespace Game::Events

#endif // SRC_EVENTS_UNIVERSITYDOORLOCKEDEVENT_HPP__
