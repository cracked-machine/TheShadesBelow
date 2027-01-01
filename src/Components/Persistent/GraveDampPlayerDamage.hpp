#ifndef SRC_COMPONENTS_PERSISTENT_GRAVEDAMPPLAYERDAMAGE_HPP__
#define SRC_COMPONENTS_PERSISTENT_GRAVEDAMPPLAYERDAMAGE_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Health the player loses per 1 second tick while standing in GraveDamp. See Sys::FumeSystem.
class GraveDampPlayerDamage : public BasePersistentScalar<uint8_t>
{
public:
  //! @brief Construct with an initial damage value and optional min/max bounds.
  //! @param value initial damage value
  //! @param min_value minimum allowed damage value
  //! @param max_value maximum allowed damage value
  GraveDampPlayerDamage( uint8_t value = 0, uint8_t min_value = 0, uint8_t max_value = 0 )
      : BasePersistentScalar<uint8_t>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "GraveDampPlayerDamage"
  [[nodiscard]] std::string class_name() const override { return "GraveDampPlayerDamage"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_GRAVEDAMPPLAYERDAMAGE_HPP__
