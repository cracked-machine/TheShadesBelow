#ifndef SRC_COMPONENTS_UNIVERSITY_OBJECTIVEDOOR_HPP__
#define SRC_COMPONENTS_UNIVERSITY_OBJECTIVEDOOR_HPP__

#include <SFML/System/Vector2.hpp>

#include <Systems/Stores/StoreKey.hpp>
#include <string_view>

namespace Game::Cmp::University
{

//! @brief The locked door of the authored room (Cmp::University::ObjectiveRoom): a world tile in its doorway, made into an obstacle by
//!        Sys::ProcGen::UniversityBuildingGenerator until Sys::UniversityLeverSystem opens it.
//! @details Blocks the Watchmen's searchlights and torchlight, see Utils::Sight.
struct ObjectiveDoor
{

  //! @brief key for spritesheet.json
  static constexpr std::string_view kNorthSprite{ "sprite.university.door.north" };
  //! @brief key for spritesheet.json
  static constexpr std::string_view kSouthSprite{ "sprite.university.door.south" };
  //! @brief key for spritesheet.json
  static constexpr std::string_view kEastSprite{ "sprite.university.door.east" };
  //! @brief key for spritesheet.json
  static constexpr std::string_view kWestSprite{ "sprite.university.door.west" };

  static constexpr std::string_view sprite_for( sf::Vector2i outward )
  {
    if ( outward.y < 0 ) return kNorthSprite;
    if ( outward.y > 0 ) return kSouthSprite;
    return outward.x > 0 ? kEastSprite : kWestSprite;
  }

  //! @brief Whether a "sprite.university.door" index is of a door in a north or south wall, passed through north-south.
  static constexpr bool is_horizontal( const Sys::SpriteKey &sprite_key )
  {
    return sprite_key == kNorthSprite or sprite_key == kSouthSprite;
  }

  //! @brief Whether this is part of the central door: the one the lines (Cmp::University::LeverPath) lead from, and the
  //! only one that reacts to the player trying it.
  bool central{ false };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_OBJECTIVEDOOR_HPP__
