#ifndef SRC_COMPONENTS_UNIVERSITY_CORRIDORBLOCK_HPP__
#define SRC_COMPONENTS_UNIVERSITY_CORRIDORBLOCK_HPP__

#include <SFML/System/Vector2.hpp>

namespace Game::Cmp::University
{

//! @brief A single floor cell of the university building's corridors, tagged with the id of the connected corridor region
//!        it belongs to, as Cmp::Crypt::PassageBlock is for the crypt's passages.
//! @details The corridors join the corridor hubs, the player spawn area and the ObjectiveRoom doorways; normally one region.
class CorridorBlock : public sf::Vector2i
{
public:
  //! @brief Construct a corridor block.
  //! @param cell The block's cell, in grid cells.
  //! @param corridor_id Id of the corridor region this block belongs to.
  CorridorBlock( sf::Vector2i cell, unsigned int corridor_id )
      : sf::Vector2i( cell ),
        corridor_id( corridor_id )
  {
  }

  //! @brief Id of the corridor region this block belongs to.
  unsigned int corridor_id{ 0 };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_CORRIDORBLOCK_HPP__
