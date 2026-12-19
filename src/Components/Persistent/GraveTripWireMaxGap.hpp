#ifndef SRC_COMPONENTS_PERSISTENT_GRAVETRIPWIREMAXGAP_HPP__
#define SRC_COMPONENTS_PERSISTENT_GRAVETRIPWIREMAXGAP_HPP__

#include <Components/Persistent/BasePersistent.hpp>
namespace Game::Cmp::Persist
{

//! @brief Max gap (grid cells) between the footprints of two orthogonally aligned graves for a trip wire to be strung between them; 0 disables trip wires. See LevelGenerator::gen_grave_trip_wires().
class GraveTripWireMaxGap : public BasePersistent<int>
{
public:
  //! @brief Construct with an initial value (grid cells) and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  GraveTripWireMaxGap( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistent<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "GraveTripWireMaxGap"
  [[nodiscard]] std::string class_name() const override { return "GraveTripWireMaxGap"; }
  //! @brief Get the human-readable detail/description text (currently unset).
  //! @return std::string empty detail string
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_GRAVETRIPWIREMAXGAP_HPP__
