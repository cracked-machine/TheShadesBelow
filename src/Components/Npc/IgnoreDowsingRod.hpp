#ifndef SRC_COMPONENTS_NPC_IGNOREDOWSINGROD_HPP__
#define SRC_COMPONENTS_NPC_IGNOREDOWSINGROD_HPP__

namespace Game::Cmp::Npc
{

//! @brief Marks an NPC that keeps moving while the player's dowsing rod is active, see "ignore_dowsingrod" in npc.json.
//! Empty, so entt views leave it out of each().
struct IgnoreDowsingRod
{
};

} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_IGNOREDOWSINGROD_HPP__
