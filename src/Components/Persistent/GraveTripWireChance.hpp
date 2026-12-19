#ifndef SRC_COMPONENTS_PERSISTENT_GRAVETRIPWIRECHANCE_HPP__
#define SRC_COMPONENTS_PERSISTENT_GRAVETRIPWIRECHANCE_HPP__

#include <Components/Persistent/BasePersistent.hpp>
namespace Game::Cmp::Persist
{

//! @brief Chance (%) that each paired grave trip wire is kept, rolled after pairing so the result is about this share of the paired wires. See LevelGenerator::gen_grave_trip_wires().
class GraveTripWireChance : public BasePersistent<int>
{
public:
  //! @brief Construct with an initial value (percent) and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  GraveTripWireChance( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistent<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "GraveTripWireChance"
  [[nodiscard]] std::string class_name() const override { return "GraveTripWireChance"; }
  //! @brief Get the human-readable detail/description text (currently unset).
  //! @return std::string empty detail string
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_GRAVETRIPWIRECHANCE_HPP__
