#ifndef SRC_COMPONENTS_VILLAGE_PROPMULTIBLOCK_HPP__
#define SRC_COMPONENTS_VILLAGE_PROPMULTIBLOCK_HPP__

#include <SFML/Graphics/Rect.hpp>

namespace Game::Cmp::Village
{

//! @brief Multi-block village prop (exterior barrels/haybales/crates, interior tables and rugs), defined geometrically
//! as a rectangle spanning all of its Cmp::Village::PropSegment parts. See Sys::ProcGen::VillagePropGenerator.
class PropMultiBlock : public sf::FloatRect
{
public:
  //! @brief Construct a multi-block covering the given rectangle.
  //! @param position Top-left world position of the multi-block.
  //! @param size Pixel dimensions of the multi-block.
  PropMultiBlock( const sf::Vector2f &position, const sf::Vector2f &size )
      : sf::FloatRect( position, size )
  {
  }
};

} // namespace Game::Cmp::Village

#endif // SRC_COMPONENTS_VILLAGE_PROPMULTIBLOCK_HPP__
