#ifndef SRC_COMPONENTS_NPC_TOUCHINGPLAYER_HPP__
#define SRC_COMPONENTS_NPC_TOUCHINGPLAYER_HPP__

namespace Game::Cmp::Npc
{

//! @brief Marks an NPC whose harmless (health >= 0) collision action has already fired for the current touch, so it
//! fires once per touch rather than every frame. Removed once the NPC stops touching the player.
//! See Sys::NpcSystem::check_once_collision().
struct TouchingPlayer
{
  //! @brief Always true; presence of the component is what marks the touch as already handled.
  bool stub{ true };
};

} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_TOUCHINGPLAYER_HPP__
