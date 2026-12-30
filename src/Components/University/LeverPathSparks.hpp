#ifndef SRC_COMPONENTS_UNIVERSITY_LEVERPATHSPARKS_HPP__
#define SRC_COMPONENTS_UNIVERSITY_LEVERPATHSPARKS_HPP__

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/PrimitiveType.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

#include <vector>

namespace Game::Cmp::University
{

//! @brief The specks rising off the open route (Cmp::University::LeverPath::State::OPEN).
//! @details One, made by ProcGen::UniversityBuildingGenerator. Spawned and moved by Sys::UniversityLeverSystem::update(),
//!          drawn by Sys::RenderGameSystem.
struct LeverPathSparks
{
  //! @brief Above every sprite (their z-order is about their world y), below the scene shaders and the visibility mask.
  static constexpr float kZOrder{ 29000.f };

  //! @brief A speck that rises off an open line and fades.
  struct Spark
  {
    //! @brief Where it is, in world pixels.
    sf::Vector2f position;
    //! @brief Its drift, in px per second.
    sf::Vector2f velocity;
    //! @brief How long it has been showing.
    sf::Time age{ sf::Time::Zero };
    //! @brief How long it shows for.
    sf::Time lifetime{ sf::Time::Zero };
    //! @brief Its shade of the line's color, at full strength.
    sf::Color color;
  };

  //! @brief The sparks showing.
  std::vector<Spark> sparks;
  //! @brief Triangle list of the sparks, in world pixels.
  sf::VertexArray vertices{ sf::PrimitiveType::Triangles };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_LEVERPATHSPARKS_HPP__
