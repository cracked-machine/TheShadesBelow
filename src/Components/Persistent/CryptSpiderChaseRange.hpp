#ifndef SRC_COMPONENTS_PERSISTENT_CRYPTSPIDERCHASERANGE_HPP__
#define SRC_COMPONENTS_PERSISTENT_CRYPTSPIDERCHASERANGE_HPP__

#include <Components/Persistent/BasePersistent.hpp>
#include <cstdint>

namespace Game::Cmp::Persist
{

//! @brief Persistent setting for how close (in cells, Chebyshev) the player must be before a spider in the Spiders crypt
//! (Sys::Crypt::SpiderCryptVariant) stops wandering and gives chase. Overrides the spiders' Cmp::Npc::Wander chase_range.
class CryptSpiderChaseRange : public BasePersistent<uint16_t>
{
public:
  //! @brief Construct a new CryptSpiderChaseRange object.
  //! @param value Initial chase range in cells.
  //! @param min_value Minimum allowed value.
  //! @param max_value Maximum allowed value.
  CryptSpiderChaseRange( uint16_t value = 0, uint16_t min_value = 0, uint16_t max_value = 0 )
      : BasePersistent<uint16_t>( value, min_value, max_value )
  {
  }

  //! @brief Returns the class name used for identification and JSON serialization.
  //! @return std::string The class name.
  [[nodiscard]] std::string class_name() const override { return "CryptSpiderChaseRange"; }
  //! @brief Returns the display detail string for this setting (currently unused/empty).
  //! @return std::string The detail string.
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_CRYPTSPIDERCHASERANGE_HPP__
