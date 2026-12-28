#ifndef SRC_UTILS_COMPASS_HPP__
#define SRC_UTILS_COMPASS_HPP__

#include <Utils/Cardinal.hpp>

#include <SFML/System/Angle.hpp>
#include <SFML/System/Vector2.hpp>

#include <array>
#include <optional>

namespace Game::Utils
{

//! @brief One of the eight compass directions: the four cardinals and the four ordinals (diagonals) between them.
//! @note  For code that needs all eight directions, such as 8-connected neighbour checks. Code that only deals in
//!        East/South/West/North should keep using Utils::Cardinal, which cannot hold a diagonal.
//!        Iterate with `for ( auto d : Compass::all() )`, or `Compass::cardinals()` / `Compass::ordinals()` for half
//!        the set; each is a std::array, so it works with std::ranges algorithms too.
class Compass
{
public:
  //! @brief The eight directions, ordered clockwise starting from East; cardinals sit on the even values.
  enum Value : int {
    //! @brief Right, unit step {1,0}
    East = 0,
    //! @brief Down-right, unit step {1,1}
    SouthEast = 1,
    //! @brief Down, unit step {0,1}
    South = 2,
    //! @brief Down-left, unit step {-1,1}
    SouthWest = 3,
    //! @brief Left, unit step {-1,0}
    West = 4,
    //! @brief Up-left, unit step {-1,-1}
    NorthWest = 5,
    //! @brief Up, unit step {0,-1}
    North = 6,
    //! @brief Up-right, unit step {1,-1}
    NorthEast = 7
  };

  //! @brief Number of distinct Compass values.
  static constexpr int Count = 8;

  //! @brief Construct a Compass, defaulting to East.
  //! @param value The initial direction.
  constexpr Compass( Value value = East )
      : m_value( value )
  {
  }

  //! @brief The Compass direction matching a cardinal direction.
  //! @param cardinal The cardinal direction to widen.
  constexpr explicit Compass( Cardinal cardinal )
      : m_value( static_cast<Value>( 2 * static_cast<int>( cardinal.value() ) ) )
  {
  }

  //! @brief Compare two Compass directions for equality.
  //! @param rhs The direction to compare against.
  //! @return true if both hold the same Value.
  constexpr bool operator==( const Compass &rhs ) const = default;

  //! @brief Get the underlying direction value.
  //! @return Value The current direction.
  [[nodiscard]] constexpr Value value() const
  {
    return m_value;
  }

  //! @brief Whether this is East, South, West or North.
  [[nodiscard]] constexpr bool is_cardinal() const
  {
    return static_cast<int>( m_value ) % 2 == 0;
  }

  //! @brief Whether this is one of the diagonals: SouthEast, SouthWest, NorthWest or NorthEast.
  [[nodiscard]] constexpr bool is_ordinal() const
  {
    return not is_cardinal();
  }

  //! @brief The matching cardinal direction, if this is one.
  //! @return std::optional<Cardinal> The cardinal direction, or std::nullopt for a diagonal.
  [[nodiscard]] constexpr std::optional<Cardinal> to_cardinal() const
  {
    if ( not is_cardinal() ) return std::nullopt;
    return Cardinal( static_cast<Cardinal::Value>( static_cast<int>( m_value ) / 2 ) );
  }

  //! @brief The unit step in grid cells: each axis is -1, 0 or 1 (y points down).
  [[nodiscard]] constexpr sf::Vector2i step() const
  {
    switch ( m_value )
    {
      case East:
        return { 1, 0 };
      case SouthEast:
        return { 1, 1 };
      case South:
        return { 0, 1 };
      case SouthWest:
        return { -1, 1 };
      case West:
        return { -1, 0 };
      case NorthWest:
        return { -1, -1 };
      case North:
        return { 0, -1 };
      case NorthEast:
        return { 1, -1 };
      default:
        return { 0, 0 };
    }
  }

  //! @brief The next direction clockwise, 45 degrees on.
  //! @return Compass East -> SouthEast -> South -> ... -> NorthEast -> East
  [[nodiscard]] constexpr Compass next() const
  {
    return { static_cast<Value>( ( static_cast<int>( m_value ) + 1 ) % Count ) };
  }

  //! @brief The rotation of this direction, clockwise from East as SFML rotates with y pointing down.
  //! @return sf::Angle 0 deg East, 45 deg SouthEast, 90 deg South, ... 315 deg NorthEast
  [[nodiscard]] constexpr sf::Angle angle() const
  {
    return sf::degrees( static_cast<float>( m_value ) * 45.f );
  }

  //! @brief All eight directions, clockwise from East.
  [[nodiscard]] static constexpr std::array<Compass, 8> all()
  {
    return { East, SouthEast, South, SouthWest, West, NorthWest, North, NorthEast };
  }

  //! @brief The four cardinal directions, clockwise from East.
  [[nodiscard]] static constexpr std::array<Compass, 4> cardinals()
  {
    return { East, South, West, North };
  }

  //! @brief The four ordinal (diagonal) directions, clockwise from SouthEast.
  [[nodiscard]] static constexpr std::array<Compass, 4> ordinals()
  {
    return { SouthEast, SouthWest, NorthWest, NorthEast };
  }

private:
  //! @brief The currently held direction.
  Value m_value;
};

} // namespace Game::Utils

#endif // SRC_UTILS_COMPASS_HPP__
