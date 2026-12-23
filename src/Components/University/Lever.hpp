#ifndef SRC_COMPONENTS_UNIVERSITY_LEVER_HPP__
#define SRC_COMPONENTS_UNIVERSITY_LEVER_HPP__

#include <cstddef>

namespace Game::Cmp::University
{

//! @brief A lever in an electrical or mechanical lab (Cmp::University::ElectricalLab, Cmp::University::MechanicalLab). Only the one whose Cmp::University::LeverPath is selected opens the authored room's
//!        doors (Cmp::University::ObjectiveDoor); the others do nothing. Placed by
//!        Sys::ProcGen::UniversityBuildingGenerator and pulled via Sys::UniversityLeverSystem.
struct Lever
{
  //! @brief "sprite.university.lever" index while the doors are closed.
  static constexpr std::size_t kClosedSprite{ 0 };
  //! @brief "sprite.university.lever" index once pulled.
  static constexpr std::size_t kOpenSprite{ 1 };

  //! @brief Whether the player has pulled the lever. It can't be pushed back.
  bool enabled{ false };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_LEVER_HPP__
