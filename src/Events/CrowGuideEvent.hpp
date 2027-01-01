#ifndef SRC_EVENTS_CROWGUIDEEVENT_HPP__
#define SRC_EVENTS_CROWGUIDEEVENT_HPP__

#include <entt/entity/entity.hpp>

namespace Game::Events
{

//! @brief Send a crow to mark a key grave the player has just seen for the first time. The crow flies in from off screen
//! in a random direction and perches on the grave, cawing whenever it is in view, until the grave is exhumed; then it
//! flies off.
//! @note Sent by Sys::GraveSystem, consumed by Sys::NpcSystem.
struct CrowGuideEvent
{
  //! @brief The grave tagged with Cmp::Grave::KeyGrave
  entt::entity key_grave{ entt::null };
};

} // namespace Game::Events

#endif // SRC_EVENTS_CROWGUIDEEVENT_HPP__
