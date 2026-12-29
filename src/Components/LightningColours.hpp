#ifndef SRC_COMPONENTS_LIGHTNINGCOLOURS_HPP__
#define SRC_COMPONENTS_LIGHTNINGCOLOURS_HPP__

#include <SFML/Graphics/Color.hpp>

namespace Game::Cmp
{

//! @brief How a lightning bolt (Cmp::LightningStrike) is coloured. Set per use by an optional "colours" object: on a
//! "lightning" side effect in items.json/npc.json, or on an apparatus.json "lightning" effect. The defaults are used
//! when it's left out.
struct LightningColours
{
  //! @brief The thick main line.
  sf::Color main{ 0, 255, 255 };
  //! @brief The thin branch lines.
  sf::Color branch{ 255, 255, 255 };
  //! @brief The full-screen flash drawn with each strike.
  sf::Color flash{ 255, 255, 255, 180 };
};

} // namespace Game::Cmp

#endif // SRC_COMPONENTS_LIGHTNINGCOLOURS_HPP__
