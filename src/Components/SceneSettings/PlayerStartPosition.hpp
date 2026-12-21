#ifndef SRC_CMP_SCENESETTINGS_PLAYERSTARTPOSITION_HPP__
#define SRC_CMP_SCENESETTINGS_PLAYERSTARTPOSITION_HPP__

#include <SFML/System/Vector2.hpp>

namespace Game::Cmp::SceneSettings
{

//! @brief Where the player starts in this scene, read from the scene data.
struct PlayerStartPosition
{
  //! @brief Top-left of the start cell, in world pixels.
  sf::Vector2f position{ 0.f, 0.f };
};

} // namespace Game::Cmp::SceneSettings

#endif // SRC_CMP_SCENESETTINGS_PLAYERSTARTPOSITION_HPP__
