#ifndef SRC_COMPONENTS_UNIVERSITY_ANTECHAMBER_HPP__
#define SRC_COMPONENTS_UNIVERSITY_ANTECHAMBER_HPP__

#include <Components/University/StructureBase.hpp>

namespace Game::Cmp::University
{

//! @brief A rectangular hall of the university building, linked to the others by corridors (Cmp::University::CorridorBlock).
//! @details The rectangle is the interior; outline() adds the wall ring. The player spawn area is the first one.
class Antechamber : public StructureBase
{
public:
  //! @brief Construct an antechamber covering the given interior.
  //! @param interior The interior, in grid cells.
  //! @param spawn Whether this is the player spawn area.
  Antechamber( sf::IntRect interior, bool spawn )
      : StructureBase( interior ),
        spawn( spawn )
  {
  }

  //! @brief Whether this is the player spawn area.
  bool spawn{ false };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_ANTECHAMBER_HPP__
