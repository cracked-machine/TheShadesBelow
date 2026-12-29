#ifndef SRC_COMPONENTS_UNIVERSITY_APPARATUSMULTIBLOCK_HPP__
#define SRC_COMPONENTS_UNIVERSITY_APPARATUSMULTIBLOCK_HPP__

#include <SFML/Graphics/Rect.hpp>

namespace Game::Cmp::University
{

//! @brief The bounds of an apparatus's multi-cell sprite, on its root entity with the Cmp::University::Apparatus. Its
//!        cells are Cmp::University::ApparatusSegment entities.
class ApparatusMultiBlock : public sf::FloatRect
{
public:
  //! @brief Construct the bounds.
  //! @param position Top-left world position.
  //! @param size Width/height in world pixels.
  ApparatusMultiBlock( const sf::Vector2f &position, const sf::Vector2f &size )
      : sf::FloatRect( position, size )
  {
  }
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_APPARATUSMULTIBLOCK_HPP__
