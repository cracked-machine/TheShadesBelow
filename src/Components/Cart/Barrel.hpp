#ifndef SRC_CMPS_CART_BARREL_HPP__
#define SRC_CMPS_CART_BARREL_HPP__

#include <Systems/Stores/StoreKey.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>
#include <tuple>
#include <utility>

namespace Game::Cmp::Cart
{

//! @brief One barrel on the cart. Each slot is one cadaver part slot in res/ui/barrel_slot.json, true once filled.
//! The barrel entities live in the graveyard, and are carried into the level complete scene (only) to be scored.
class Barrel
{
public:
  //! @brief Number of part slots.
  [[nodiscard]] static constexpr std::size_t size() { return std::tuple_size_v<decltype( m_slots )>; }

  //! @brief The cadaver part sprite of the slot at `idx`, e.g. "sprite.grave.cadaver.skull".
  //! @param idx Slot position, in the fixed (scoring) order.
  [[nodiscard]] std::string_view name( std::size_t idx ) const { return m_slots.at( idx ).first; }

  //! @brief True if the slot at `idx` is filled.
  //! @param idx Slot position, in the fixed (scoring) order.
  [[nodiscard]] bool has( std::size_t idx ) const { return m_slots.at( idx ).second; }

  //! @brief Iterate the {sprite, filled} slots, in the fixed (scoring) order. Read-only: use fill() to change a slot.
  [[nodiscard]] auto begin() const { return m_slots.cbegin(); }
  [[nodiscard]] auto end() const { return m_slots.cend(); }

  //! @brief True if `sprite` is a cadaver part, i.e. one of the slots.
  //! @param sprite The sprite, e.g. "sprite.grave.cadaver.skull".
  [[nodiscard]] static bool is_part( const Sys::SpriteKey &sprite )
  {
    return std::ranges::contains( Barrel{}.m_slots, std::string_view( sprite.str() ), &std::pair<std::string_view, bool>::first );
  }

  //! @brief True if the slot for a cadaver part sprite is filled.
  //! @param sprite The part's sprite, e.g. "sprite.grave.cadaver.skull".
  //! @return False if the slot is empty, or if `sprite` is not a cadaver part.
  [[nodiscard]] bool has( const Sys::SpriteKey &sprite ) const
  {
    return std::ranges::any_of( m_slots, [&sprite]( const auto &entry ) { return entry.second and sprite.str() == entry.first; } );
  }

  //! @brief Fill the slot for a cadaver part sprite. Does nothing if `sprite` is not a cadaver part.
  //! @param sprite The part's sprite, e.g. "sprite.grave.cadaver.skull".
  void fill( const Sys::SpriteKey &sprite )
  {
    for ( auto &[name, filled] : m_slots )
    {
      if ( sprite.str() == name ) { filled = true; }
    }
  }

  //! @brief Number of filled part slots.
  [[nodiscard]] std::size_t filled_count() const
  {
    return static_cast<std::size_t>( std::ranges::count_if( m_slots, []( const auto &entry ) { return entry.second; } ) );
  }

  //! @brief True when every part slot is filled.
  [[nodiscard]] bool is_full() const { return filled_count() == m_slots.size(); }

private:
  std::array<std::pair<std::string_view, bool>, 6> m_slots{ {
      { "sprite.grave.cadaver.skull", false },
      { "sprite.grave.cadaver.torso", false },
      { "sprite.grave.cadaver.leftarm", false },
      { "sprite.grave.cadaver.rightarm", false },
      { "sprite.grave.cadaver.leftleg", false },
      { "sprite.grave.cadaver.rightleg", false },
  } };
};

} // namespace Game::Cmp::Cart

#endif // SRC_CMPS_CART_BARREL_HPP__
