#ifndef SRC_COMPONENTS_UNIVERSITY_LEVER_HPP__
#define SRC_COMPONENTS_UNIVERSITY_LEVER_HPP__

#include <entt/entity/entity.hpp>

#include <cstddef>

namespace Game::Cmp::University
{

//! @brief A lever in an electrical or mechanical lab (Cmp::University::ElectricalLab, Cmp::University::MechanicalLab).
//!        Every lever starts its room's apparatus (Cmp::University::Apparatus); only the one whose
//!        Cmp::University::LeverPath is selected also opens the authored room's doors (Cmp::University::ObjectiveDoor).
//!        Placed by Sys::ProcGen::UniversityBuildingGenerator and pulled via Sys::UniversityLeverSystem. Reset by
//!        Sys::UniversityApparatusSystem once its apparatus stops running.
struct Lever
{
  //! @brief "sprite.university.lever" index while the doors are closed.
  static constexpr std::size_t kClosedSprite{ 0 };
  //! @brief "sprite.university.lever" index once pulled.
  static constexpr std::size_t kOpenSprite{ 1 };

  //! @brief Whether the lever is pulled. It can't be pushed back: it resets once its apparatus stops running.
  bool enabled{ false };
  //! @brief The Cmp::University::Apparatus root entity it starts, or entt::null if its room has none.
  entt::entity apparatus{ entt::null };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_LEVER_HPP__
