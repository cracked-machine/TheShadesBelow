#ifndef SRC_COMPONENTS_PERSISTENT_VILLAGEBUILDINGMAXCOUNT_HPP__
#define SRC_COMPONENTS_PERSISTENT_VILLAGEBUILDINGMAXCOUNT_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Maximum number of buildings placed in the village scene (fewer if placement attempts run out). See ProcGen::VillageBuildingGenerator::generate().
class VillageBuildingMaxCount : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  VillageBuildingMaxCount( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "VillageBuildingMaxCount"
  [[nodiscard]] std::string class_name() const override { return "VillageBuildingMaxCount"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_VILLAGEBUILDINGMAXCOUNT_HPP__
