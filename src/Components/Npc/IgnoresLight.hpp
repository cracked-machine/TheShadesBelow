#ifndef SRC_COMPONENTS_NPC_IGNORESLIGHT_HPP__
#define SRC_COMPONENTS_NPC_IGNORESLIGHT_HPP__

namespace Game::Cmp::Npc
{

//! @brief The NPC is not held back by light (torches, lava, ...): it walks into lit cells and reaches a player standing
//! in light, see "ignores_light" in npc.json. Without it, lights block an NPC's steps and pathfinding.
struct IgnoresLight
{
};

} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_IGNORESLIGHT_HPP__
