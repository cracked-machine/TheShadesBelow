#ifndef SRC_COMPONENTS_NPC_PLANTDAMAGE_HPP__
#define SRC_COMPONENTS_NPC_PLANTDAMAGE_HPP__

namespace Game::Cmp::Npc
{

//! @brief Marks an NPC that plants can kill or damage, see "damage_from_plants" in npc.json.
//! Empty, so entt views leave it out of each().
struct PlantDamage
{
};

} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_PLANTDAMAGE_HPP__
