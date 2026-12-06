#ifndef SRC_COMPONENTS_VILLAGE_SCHOOLENTRANCE_HPP__
#define SRC_COMPONENTS_VILLAGE_SCHOOLENTRANCE_HPP__

#include <SFML/System/Vector2.hpp>

#include <cstddef>

namespace Game::Cmp::Village
{

//! @brief Added to the Cmp::Village::Building entity whose doorway leads to the school scene.
//! @details Set up by Sys::ProcGen::VillageBuildingGenerator::mark_school(). The doorway is one of the building's own
//!          (Cmp::Village::Building::m_doorways), marked by a "sprite.village.school.sign.complete" beside it. Dr Knox flees
//!          through it (see Sys::DrKnoxSystem), after which it is open and takes the player to the school.
class SchoolEntrance
{
public:
  //! @brief Construct a new SchoolEntrance object.
  //! @param doorway_index Index of the school doorway in the building's Cmp::Village::Building::m_doorways.
  //! @param inside_px Top-left world pixel position of the interior floor cell just inside the doorway.
  SchoolEntrance( std::size_t doorway_index, sf::Vector2f inside_px )
      : m_doorway_index( doorway_index ),
        m_inside_px( inside_px )
  {
  }

  //! @brief Index of the school doorway in the building's Cmp::Village::Building::m_doorways.
  [[nodiscard]] std::size_t get_doorway_index() const { return m_doorway_index; }

  //! @brief Top-left world pixel position of the interior floor cell just inside the doorway.
  [[nodiscard]] sf::Vector2f get_inside_px() const { return m_inside_px; }

  //! @brief Whether walking through the doorway enters the school scene.
  [[nodiscard]] bool is_open() const { return m_open; }

  //! @brief Set whether walking through the doorway enters the school scene.
  void set_open( bool open ) { m_open = open; }

private:
  std::size_t m_doorway_index;
  sf::Vector2f m_inside_px;
  bool m_open{ false };
};

} // namespace Game::Cmp::Village

#endif // SRC_COMPONENTS_VILLAGE_SCHOOLENTRANCE_HPP__
