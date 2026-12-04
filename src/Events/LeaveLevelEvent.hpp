#ifndef SRC_EVENTS_LEAVELEVELEVENT_HPP__
#define SRC_EVENTS_LEAVELEVELEVENT_HPP__

namespace Game::Events
{

//! @brief Request to leave the graveyard by the horse and complete the level.
//! @note Sent by Sys::CompleteGraveyardPromptOverlaySystem when the player confirms the prompt. Handled by Sys::CartHorseSystem.
struct LeaveLevelEvent
{
};

} // namespace Game::Events

#endif // SRC_EVENTS_LEAVELEVELEVENT_HPP__
