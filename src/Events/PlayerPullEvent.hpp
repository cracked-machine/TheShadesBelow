#ifndef SRC_EVENTS_PLAYERPULLEVENT_HPP__
#define SRC_EVENTS_PLAYERPULLEVENT_HPP__

#include <SFML/System/Vector2.hpp>

namespace Game::Events
{

//! @brief Drag the player by an external force, e.g. a wormhole's gravity well.
//! @note Consumed by PlayerSystem::on_player_pull_event(), which applies each axis only if the move is valid, so the
//! player is never pulled into walls, obstacles or lethal hazards.
class PlayerPullEvent
{
public:
  //! @param displacement The offset (px) to move the player by this frame.
  explicit PlayerPullEvent( sf::Vector2f displacement )
      : m_displacement( displacement )
  {
  }
  sf::Vector2f m_displacement;
};

} // namespace Game::Events

#endif // SRC_EVENTS_PLAYERPULLEVENT_HPP__
