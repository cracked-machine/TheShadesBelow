#ifndef SRC_COMPONENTS_UNIVERSITY_OBJECTIVEDOOR_HPP__
#define SRC_COMPONENTS_UNIVERSITY_OBJECTIVEDOOR_HPP__

#include <SFML/System/Vector2.hpp>

#include <cstddef>

namespace Game::Cmp::University
{

//! @brief The locked door of the authored room (Cmp::University::ObjectiveRoom): a world tile in its doorway, made into an obstacle by
//!        Sys::ProcGen::UniversityBuildingGenerator until Sys::UniversityLeverSystem opens it.
//! @details Blocks the Watchmen's searchlights and torchlight, see Utils::Sight.
struct ObjectiveDoor
{
  //! @brief "sprite.university.door" index of a door in a room's north wall.
  static constexpr std::size_t kNorthSprite{ 0 };
  //! @brief "sprite.university.door" index of a door in a room's south wall.
  static constexpr std::size_t kSouthSprite{ 1 };
  //! @brief "sprite.university.door" index of a door in a room's east wall.
  static constexpr std::size_t kEastSprite{ 2 };
  //! @brief "sprite.university.door" index of a door in a room's west wall.
  static constexpr std::size_t kWestSprite{ 3 };

  //! @brief The "sprite.university.door" index of a door, by the wall of its room it is in.
  //! @param outward Unit step out of the room through the door.
  static constexpr std::size_t sprite_for( sf::Vector2i outward )
  {
    if ( outward.y < 0 ) return kNorthSprite;
    if ( outward.y > 0 ) return kSouthSprite;
    return outward.x > 0 ? kEastSprite : kWestSprite;
  }

  //! @brief Whether a "sprite.university.door" index is of a door in a north or south wall, passed through north-south.
  static constexpr bool is_horizontal( std::size_t sprite_idx )
  {
    return sprite_idx == kNorthSprite or sprite_idx == kSouthSprite;
  }

  //! @brief Whether this is part of the central door: the one the lines (Cmp::University::LeverPath) lead from, and the
  //! only one that reacts to the player trying it.
  bool central{ false };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_OBJECTIVEDOOR_HPP__
