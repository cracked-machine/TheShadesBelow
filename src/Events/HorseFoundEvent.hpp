#ifndef SRC_EVENTS_HORSEFOUNDEVENT_HPP__
#define SRC_EVENTS_HORSEFOUNDEVENT_HPP__

#include <SFML/Graphics/Rect.hpp>

namespace Game::Events
{

//! @brief Notification that the player has found their horse in the village, ending the game.
//! @note Sent by Sys::VillageHorseSystem. See Sys::TooltipOverlaySystem.
struct HorseFoundEvent
{
  //! @brief World bounds of the horse, e.g. to place a tooltip above it
  sf::FloatRect horse_bounds;
};

} // namespace Game::Events

#endif // SRC_EVENTS_HORSEFOUNDEVENT_HPP__
