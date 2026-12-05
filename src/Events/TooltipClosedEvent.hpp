#ifndef SRC_EVENTS_TOOLTIPCLOSEDEVENT_HPP__
#define SRC_EVENTS_TOOLTIPCLOSEDEVENT_HPP__

#include <string>

namespace Game::Events
{

//! @brief Notification that a displayed tooltip has closed: dismissed with Enter, or its timer expired. Not sent when
//! tooltips are cancelled by a scene change. Lets a system act once a pausing tooltip has been read.
//! @note Sent by Sys::TooltipOverlaySystem.
struct TooltipClosedEvent
{
  //! @brief The id of the closed tooltip, as in res/json/tooltips.json
  std::string id;
};

} // namespace Game::Events

#endif // SRC_EVENTS_TOOLTIPCLOSEDEVENT_HPP__
