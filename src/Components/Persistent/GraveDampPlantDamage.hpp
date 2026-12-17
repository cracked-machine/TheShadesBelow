#ifndef SRC_COMPONENTS_PERSISTENT_GRAVEDAMPPLANTDAMAGE_HPP__
#define SRC_COMPONENTS_PERSISTENT_GRAVEDAMPPLANTDAMAGE_HPP__

#include <Components/Persistent/BasePersistent.hpp>
namespace Game::Cmp::Persist
{

//! @brief Health every plant (grass and cobwebs included) loses per 1 second tick while standing in GraveDamp. See
//! Sys::GraveDampSystem.
class GraveDampPlantDamage : public BasePersistent<uint8_t>
{
public:
  //! @brief Construct with an initial damage value and optional min/max bounds.
  //! @param value initial damage value
  //! @param min_value minimum allowed damage value
  //! @param max_value maximum allowed damage value
  GraveDampPlantDamage( uint8_t value = 0, uint8_t min_value = 0, uint8_t max_value = 0 )
      : BasePersistent<uint8_t>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "GraveDampPlantDamage"
  [[nodiscard]] std::string class_name() const override { return "GraveDampPlantDamage"; }
  //! @brief Get the human-readable detail/description text (currently unset).
  //! @return std::string empty detail string
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_GRAVEDAMPPLANTDAMAGE_HPP__
