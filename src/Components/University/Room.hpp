#ifndef SRC_COMPONENTS_UNIVERSITY_ROOM_HPP__
#define SRC_COMPONENTS_UNIVERSITY_ROOM_HPP__

#include <Components/University/StructureBase.hpp>
#include <Utils/Grid.hpp>

#include <cstddef>
#include <utility>
#include <vector>

namespace Game::Cmp::University
{

//! @brief A generated room of the university building: a piece of the space left around the antechambers and corridors.
//! @details Rooms aren't rectangular, so the rectangle is the bounding box and `cells` the interior. Its doorways are the
//!          one-cell gaps opened into the corridors or a neighbouring room.
class Room : public StructureBase
{
public:
  //! @brief Construct a room from its interior cells.
  //! @param id The room's id: its index among the generated rooms, from 0.
  //! @param cells The interior cells, in grid cells.
  Room( std::size_t id, std::vector<sf::Vector2i> cells )
      : StructureBase( Utils::Grid::bounding_box( cells ) ),
        id( id ),
        cells( std::move( cells ) )
  {
  }

  //! @brief The room's id: its index among the generated rooms, from 0.
  std::size_t id{ 0 };
  //! @brief The interior cells, in grid cells.
  std::vector<sf::Vector2i> cells;
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_ROOM_HPP__
