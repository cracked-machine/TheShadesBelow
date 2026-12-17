#ifndef SRC_SYSTEMS_THREATS_SINKHOLEHAZARDSYSTEM_HPP__
#define SRC_SYSTEMS_THREATS_SINKHOLEHAZARDSYSTEM_HPP__

#include <Components/Hazard/SinkholeCell.hpp>
#include <Systems/Threats/HazardFieldSystem.hpp>
#include <Systems/Threats/HazardTraits.hpp>

namespace Game::Sys
{

class SinkHoleHazardSystem;
extern template class HazardFieldSystem<SinkHoleHazardSystem, Cmp::SinkholeCell>;

//! @brief Sinkhole hazard field: kills the player (FALLING) on contact, and re-sprites each cell's edges as the field
//! grows so it reads as one continuous hole.
class SinkHoleHazardSystem final : public HazardFieldSystem<SinkHoleHazardSystem, Cmp::SinkholeCell>
{
public:
  using HazardFieldSystem<SinkHoleHazardSystem, Cmp::SinkholeCell>::HazardFieldSystem;

private:
  friend class HazardFieldSystem<SinkHoleHazardSystem, Cmp::SinkholeCell>;

  //! @brief HazardFieldSystem hook: retile the new cell and its neighbours, see retile_sinkhole_cell_and_neighbours().
  //! @param entity The new hazard cell entity.
  //! @param pos The new cell's position.
  void on_cell_promoted( entt::entity entity, const Cmp::Position &pos );

  //! @brief HazardFieldSystem hook: the player falls if the centre probe (Utils::Collision::lethal_hazard_probe) is over
  //! this cell, unless PlayerSystem is balancing them on its edge (Cmp::Player::HazardBalance).
  //! @return true once the player falls, to stop checking further cells.
  bool on_player_contact( entt::entity pc_entt, Cmp::PlayerStats &player_stats, const Cmp::Position &player_pos, entt::entity hazard_entt,
                          const Cmp::Position &hazard_pos );

  //! @brief Pick the sinkhole edge sprite for `entity` from which of its 4 cardinal neighbours are also
  //! hazard cells (looked up in m_field_sm), and swap its AnimData sprite to match. Also sets/removes
  //! Cmp::Hazard::SinkholeCorners for any inner corners (both adjacent sides open, diagonal not).
  //! @param entity The hazard cell entity to re-sprite.
  //! @param pos The entity's position.
  void update_sinkhole_sprite( entt::entity entity, const Cmp::Position &pos );

  //! @brief Re-sprite a newly added sinkhole cell and each of its 8 surrounding sinkhole neighbours so the
  //! shared edges open up and the field reads as one continuous sinkhole.
  //! @param entity The newly added hazard cell entity.
  //! @param pos The entity's position.
  void retile_sinkhole_cell_and_neighbours( entt::entity entity, const Cmp::Position &pos );
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_THREATS_SINKHOLEHAZARDSYSTEM_HPP__
