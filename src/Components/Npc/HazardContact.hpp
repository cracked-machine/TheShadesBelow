#ifndef SRC_COMPONENTS_NPC_HAZARDCONTACT_HPP__
#define SRC_COMPONENTS_NPC_HAZARDCONTACT_HPP__

#include <entt/entity/entity.hpp>

namespace Game::Cmp::Npc
{

//! @brief The HazardType cell (e.g. Cmp::SinkholeCell) that last damaged this NPC, so hazard damage is applied once per
//! cell entered. Removed once the NPC is clear of every HazardType cell. See Utils::Hazard::damage_npcs_entering().
template <typename HazardType>
struct HazardContact
{
  entt::entity cell{ entt::null };
};

} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_HAZARDCONTACT_HPP__
