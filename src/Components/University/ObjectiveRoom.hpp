#ifndef SRC_COMPONENTS_UNIVERSITY_OBJECTIVEROOM_HPP__
#define SRC_COMPONENTS_UNIVERSITY_OBJECTIVEROOM_HPP__

#include <Components/University/StructureBase.hpp>
#include <Utils/Grid.hpp>

#include <utility>
#include <vector>

namespace Game::Cmp::University
{

//! @brief A room authored in the scene (levelgen "objective" tiles), with its own wall ring; generation leaves it as
//!        authored.
//! @details The rectangle is the interior's bounding box and `cells` the interior; outline() adds the wall ring. Its doorways
//!          are the gaps in that ring, each closed by a Cmp::University::ObjectiveDoor.
class ObjectiveRoom : public StructureBase
{
public:
  //! @brief Construct an authored room from its interior cells and the gaps in its wall ring.
  //! @param cells The interior cells, in grid cells.
  //! @param doorways The gaps in the wall ring.
  ObjectiveRoom( std::vector<sf::Vector2i> cells, std::vector<Doorway> doorways )
      : StructureBase( Utils::Grid::bounding_box( cells ) ),
        cells( std::move( cells ) )
  {
    this->doorways = std::move( doorways );
  }

  //! @brief The interior cells, in grid cells.
  std::vector<sf::Vector2i> cells;
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_OBJECTIVEROOM_HPP__
