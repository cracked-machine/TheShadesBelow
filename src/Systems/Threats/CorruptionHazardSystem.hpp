#ifndef SRC_SYSTEMS_THREATS_CORRUPTIONHAZARDSYSTEM_HPP__
#define SRC_SYSTEMS_THREATS_CORRUPTIONHAZARDSYSTEM_HPP__

#include <Components/Hazard/CorruptionCell.hpp>
#include <Systems/Threats/HazardFieldSystem.hpp>
#include <Systems/Threats/HazardTraits.hpp>

namespace Game::Sys
{

//! @brief HazardFieldSystem hook: reset the player's footstep SFX to the scene's default; on_player_contact()
//! overrides it with MUD while they are on the field.
//! @param pc_entt The player entity.
template <>
void HazardFieldSystem<Cmp::CorruptionCell>::before_player_contact_check( entt::entity pc_entt );

//! @brief HazardFieldSystem hook: drain the player's health while they overlap this cell.
//! @return true if the player overlaps the cell, to stop checking further cells.
template <>
bool HazardFieldSystem<Cmp::CorruptionCell>::on_player_contact( entt::entity pc_entt, Cmp::PlayerStats &player_stats,
                                                                const Cmp::Position &player_pos, entt::entity hazard_entt,
                                                                const Cmp::Position &hazard_pos );

extern template class HazardFieldSystem<Cmp::CorruptionCell>;

//! @brief Corruption hazard field: drains the player's health (Cmp::Persist::CorruptionDamage) while they stand in it,
//! with MUD footsteps, until they decay (DECAYING). Its behaviour is in the HazardFieldSystem<Cmp::CorruptionCell> hook
//! specialisations above; this class only gives the system its name.
class CorruptionHazardSystem final : public HazardFieldSystem<Cmp::CorruptionCell>
{
public:
  using HazardFieldSystem<Cmp::CorruptionCell>::HazardFieldSystem;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_THREATS_CORRUPTIONHAZARDSYSTEM_HPP__
