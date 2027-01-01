#ifndef SRC_COMPONENTS_PERSISTENT_VILLAGEBUILDINGCLEARANCE_HPP__
#define SRC_COMPONENTS_PERSISTENT_VILLAGEBUILDINGCLEARANCE_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Minimum empty grid cells between neighbouring village buildings, and between a building and the scene's boundary wall, measured from their walls and cap rows. See ProcGen::VillageBuildingGenerator::generate().
class VillageBuildingClearance : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  VillageBuildingClearance( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "VillageBuildingClearance"
  [[nodiscard]] std::string class_name() const override { return "VillageBuildingClearance"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_VILLAGEBUILDINGCLEARANCE_HPP__
