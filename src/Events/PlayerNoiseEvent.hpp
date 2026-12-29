#ifndef SRC_EVENTS_PLAYERNOISEEVENT_HPP__
#define SRC_EVENTS_PLAYERNOISEEVENT_HPP__

#include <SFML/System/Vector2.hpp>

namespace Game::Events
{

//! @brief The player made a loud noise, e.g. smashing or blowing open a secret passage door. NPCs that can hear it turn
//!        towards it: see Sys::WatchmanSystem.
struct PlayerNoiseEvent
{
  //! @brief Where the noise came from, in world pixels.
  sf::Vector2f source;
};

} // namespace Game::Events

#endif // SRC_EVENTS_PLAYERNOISEEVENT_HPP__
