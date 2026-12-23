#ifndef SRC_COMPONENTS_UNIVERSITY_WEARLEVEL_HPP__
#define SRC_COMPONENTS_UNIVERSITY_WEARLEVEL_HPP__

#include <SFML/System/Time.hpp>

namespace Game::Cmp::University
{

//! @brief How worn a university room door (Cmp::University::RoomDoor) is from NPCs knocking on it, see
//!        Sys::UniversityRoomDoorSystem. Kept between knocks, so a door knocked on again carries on from where it was.
struct WearLevel
{
  //! @brief Time between two knocks by the NPCs at a door.
  static constexpr sf::Time kKnockInterval{ sf::seconds( 3.f ) };
  //! @brief The level of an unworn door.
  static constexpr float kFull{ 100.f };

  //! @brief kFull when unworn; the door is destroyed once this is at or below 0.
  float m_level{ kFull };
  //! @brief Time since the last knock. Starts at kKnockInterval, so the first knock comes at once.
  sf::Time knock_timer{ kKnockInterval };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_WEARLEVEL_HPP__
