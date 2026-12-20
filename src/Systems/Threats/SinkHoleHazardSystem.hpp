#ifndef SRC_SYSTEMS_THREATS_SINKHOLEHAZARDSYSTEM_HPP__
#define SRC_SYSTEMS_THREATS_SINKHOLEHAZARDSYSTEM_HPP__

#include <Components/Hazard/SinkholeCell.hpp>
#include <Systems/Threats/HazardFieldSystem.hpp>
#include <Systems/Threats/HazardTraits.hpp>

namespace Game::Sys
{

//! @brief HazardFieldSystem hook: the player falls if the centre probe (Utils::Collision::lethal_hazard_probe) is over
//! this cell, unless PlayerSystem is balancing them on its edge (Cmp::Player::HazardBalance).
//! @return true once the player falls, to stop checking further cells.
template <>
bool HazardFieldSystem<Cmp::SinkholeCell>::on_player_contact( entt::entity pc_entt, Cmp::PlayerStats &player_stats, const Cmp::Position &player_pos,
                                                              entt::entity hazard_entt, const Cmp::Position &hazard_pos );

//! @brief HazardFieldSystem hook: re-sprite the new cell and its 8 surrounding sinkhole neighbours so the shared edges
//! open up and the field reads as one continuous sinkhole.
template <>
void HazardFieldSystem<Cmp::SinkholeCell>::on_cell_promoted( entt::entity entity, const Cmp::Position &pos );

extern template class HazardFieldSystem<Cmp::SinkholeCell>;

//! @brief Sinkhole hazard field: kills the player (FALLING) on contact, and re-sprites each cell's edges as the field
//! grows so it reads as one continuous hole. Its behaviour is in the HazardFieldSystem<Cmp::SinkholeCell> hook
//! specialisations above; this class only gives the system its name.
class SinkHoleHazardSystem final : public HazardFieldSystem<Cmp::SinkholeCell>
{
public:
  using HazardFieldSystem<Cmp::SinkholeCell>::HazardFieldSystem;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_THREATS_SINKHOLEHAZARDSYSTEM_HPP__
