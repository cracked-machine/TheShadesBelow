#ifndef SRC_COMPONENTS_NPC_NPCFOOTSTEP_HPP__
#define SRC_COMPONENTS_NPC_NPCFOOTSTEP_HPP__

namespace Game::Cmp::Npc
{

//! @brief Tags a footprint (Cmp::FootStepTimer) left by an NPC rather than the player, e.g. Dr Knox fleeing through the
//! village. Watchmen don't follow these (see Sys::WatchmanSystem), and they fade after Cmp::Persist::NpcFootstepFadeDelay.
struct NpcFootstep
{
};

} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_NPCFOOTSTEP_HPP__
