#ifndef SRC_EVENTS_LIGHTNINGEVENT_HPP__
#define SRC_EVENTS_LIGHTNINGEVENT_HPP__

#include <entt/entity/entity.hpp>

namespace Game::Events
{

//! @brief Triggers a lightning strike on `target_entt` (the player or a lightning rod), causing the lightning
//! system to fire on its next update.
struct LightningEvent
{
  //! @brief The strike target. If entt::null, LightningSystem picks a working lightning rod in view, otherwise the player.
  entt::entity target_entt{ entt::null };
};

} // namespace Game::Events

#endif // SRC_EVENTS_LIGHTNINGEVENT_HPP__
