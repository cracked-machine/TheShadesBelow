#ifndef SRC_COMPONENTS_UNIVERSITY_CORRIDORBLOCK_HPP__
#define SRC_COMPONENTS_UNIVERSITY_CORRIDORBLOCK_HPP__

#include <SFML/System/Vector2.hpp>

namespace Game::Cmp::University
{

//! @brief A single floor cell of a corridor of the university building, tagged with the id of the corridor it belongs to,
//!        as Cmp::Crypt::PassageBlock is for the crypt's passages.
//! @details A cell where corridors cross, or where a corridor runs through an antechamber, belongs to whichever was
//!          carved first, so each cell has at most one block.
class CorridorBlock : public sf::Vector2i
{
public:
  //! @brief Construct a corridor block.
  //! @param cell The block's cell, in grid cells.
  //! @param corridor_id Id of the corridor this block belongs to.
  CorridorBlock( sf::Vector2i cell, unsigned int corridor_id )
      : sf::Vector2i( cell ),
        corridor_id( corridor_id )
  {
  }

  //! @brief Id of the corridor this block belongs to.
  unsigned int corridor_id{ 0 };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_CORRIDORBLOCK_HPP__
