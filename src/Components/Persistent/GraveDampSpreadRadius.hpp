#ifndef SRC_COMPONENTS_PERSISTENT_GRAVEDAMPSPREADRADIUS_HPP__
#define SRC_COMPONENTS_PERSISTENT_GRAVEDAMPSPREADRADIUS_HPP__

#include <Components/Persistent/BasePersistent.hpp>
namespace Game::Cmp::Persist
{

//! @brief Furthest a GraveDamp cloud spreads from its grave, in grid cells. See Sys::GraveDampSystem.
class GraveDampSpreadRadius : public BasePersistent<uint8_t>
{
public:
  //! @brief Construct with an initial radius value and optional min/max bounds.
  //! @param value initial radius value
  //! @param min_value minimum allowed radius value
  //! @param max_value maximum allowed radius value
  GraveDampSpreadRadius( uint8_t value = 0, uint8_t min_value = 0, uint8_t max_value = 0 )
      : BasePersistent<uint8_t>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "GraveDampSpreadRadius"
  [[nodiscard]] std::string class_name() const override { return "GraveDampSpreadRadius"; }
  //! @brief Get the human-readable detail/description text (currently unset).
  //! @return std::string empty detail string
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_GRAVEDAMPSPREADRADIUS_HPP__
