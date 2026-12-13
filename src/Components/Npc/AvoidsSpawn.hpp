#ifndef SRC_COMPONENTS_NPC_AVOIDSSPAWN_HPP__
#define SRC_COMPONENTS_NPC_AVOIDSSPAWN_HPP__

namespace Game::Cmp::Npc
{

//! @brief The NPC never steps onto a Cmp::SpawnArea cell, wandering or chasing, see "avoids_spawn" in npc.json.
//! Without it, only lights hold an NPC back from the player's spawn area.
struct AvoidsSpawn
{
};

} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_AVOIDSSPAWN_HPP__
