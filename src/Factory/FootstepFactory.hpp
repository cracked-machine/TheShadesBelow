#ifndef SRC_FACTORY_FOOTSTEPFACTORY_HPP__
#define SRC_FACTORY_FOOTSTEPFACTORY_HPP__

#include <Systems/Stores/StoreKey.hpp>

#include <entt/entity/fwd.hpp>

// clang-format off
namespace Game::Cmp { class Direction; class Position; }
// clang-format on

namespace Game::Factory::Footstep
{

//! @brief Create a footprint entity: Position, Direction, Cmp::FootStepTimer, Cmp::FootStepAlpha, ZOrderValue and
//! AnimData. Sys::FootstepSystem fades and then destroys it.
//! @param reg
//! @param pos Where the footprint is left.
//! @param dir Direction of travel, picks the footprint frame. Must be a unit cardinal or (unnormalised) diagonal step.
//! @param sprite_type Footprint spritesheet, laid out like "sprite.player.footsteps": [0: right] [1: left] [2: down]
//! [3: up]. Diagonals reuse a cardinal frame rotated 45 degrees.
//! @return entt::entity The footprint, or entt::null if `dir` has no footprint frame (e.g. not moving).
entt::entity create( entt::registry &reg, const Cmp::Position &pos, const Cmp::Direction &dir, const Sys::SpriteKey &sprite_type );

} // namespace Game::Factory::Footstep

#endif // SRC_FACTORY_FOOTSTEPFACTORY_HPP__
