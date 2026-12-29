#ifndef SRC_COMPONENTS_UNIVERSITY_SECRETPASSAGE_HPP__
#define SRC_COMPONENTS_UNIVERSITY_SECRETPASSAGE_HPP__

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Time.hpp>
#include <entt/entity/entity.hpp>

#include <array>
#include <cstddef>
#include <optional>
#include <vector>

namespace Game::Cmp::University
{

//! @brief A secret passage through the university building's walled-in space, joining two corridors in a straight line.
//!        Each end is closed by a strip of Cmp::University::SecretPassageDoor tiles that look like walls. Made by
//!        Sys::ProcGen::UniversityBuildingGenerator (see Factory::University::create_secret_passage()) and opened by
//!        Sys::UniversitySecretPassageSystem.
//! @details The entity is in the building grid at the interior and door cells, so its floor is laid under the doors too.
struct SecretPassage
{
  //! @brief The wear of an end nobody has dug at yet.
  static constexpr float kFull{ 100.f };

  //! @brief One end of the passage.
  struct End
  {
    //! @brief The end's door cells, in grid cells: a strip as wide as the passage.
    sf::IntRect cells;
    //! @brief The door (wall main) entities, one per cell, each with a Cmp::University::SecretPassageDoor while closed.
    std::vector<entt::entity> doors;
    //! @brief kFull when undug; a shovel opens the end once this is at or below 0.
    float wear{ kFull };
    //! @brief Time left on a bomb's fuse set against this end, if any.
    std::optional<sf::Time> fuse;
    //! @brief Whether the end is open.
    bool open{ false };
  };

  //! @brief The passage floor between the ends, in grid cells.
  sf::IntRect interior;
  //! @brief The two ends: the north or west one first.
  std::array<End, 2> ends;
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_SECRETPASSAGE_HPP__
