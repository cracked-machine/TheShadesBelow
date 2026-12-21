#ifndef SRC_COMPONENTS_UNIVERSITY_DOOR_HPP__
#define SRC_COMPONENTS_UNIVERSITY_DOOR_HPP__

#include <cstddef>

namespace Game::Cmp::University
{

//! @brief A closed door: a world tile in an authored room's doorway, made into an obstacle by
//!        Sys::ProcGen::UniversityBuildingGenerator until Sys::UniversityLeverSystem opens it.
//! @details Blocks the Watchmen's searchlights and torchlight, see Utils::Sight.
struct Door
{
  //! @brief "sprite.university.door" index of a door in a horizontal wall.
  static constexpr std::size_t kHorizontalSprite{ 0 };
  //! @brief "sprite.university.door" index of a door in a vertical wall.
  static constexpr std::size_t kVerticalSprite{ 1 };

  //! @brief Whether this is part of the central door: the one the lines (Cmp::University::LeverPath) lead from, and the
  //! only one that reacts to the player trying it.
  bool central{ false };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_DOOR_HPP__
