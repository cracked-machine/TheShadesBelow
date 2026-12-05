#ifndef SRC_COMPONENTS_PLAYER_MOVEMENTLOCK_HPP__
#define SRC_COMPONENTS_PLAYER_MOVEMENTLOCK_HPP__

namespace Game::Cmp::Player
{

//! @brief Added to the player entity to hold the player in place until it is removed, e.g. while Dr Knox takes his
//! head start (see Sys::DrKnoxSystem). Suppresses player movement like Cmp::Player::MovementSuppressTimer.
struct MovementLock
{
};

} // namespace Game::Cmp::Player

#endif // SRC_COMPONENTS_PLAYER_MOVEMENTLOCK_HPP__
