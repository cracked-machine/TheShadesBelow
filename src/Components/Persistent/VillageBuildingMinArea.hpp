#ifndef SRC_COMPONENTS_PERSISTENT_VILLAGEBUILDINGMINAREA_HPP__
#define SRC_COMPONENTS_PERSISTENT_VILLAGEBUILDINGMINAREA_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Minimum village building interior area, in grid cells (inside the wall ring). See ProcGen::VillageBuildingGenerator::generate().
class VillageBuildingMinArea : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  VillageBuildingMinArea( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "VillageBuildingMinArea"
  [[nodiscard]] std::string class_name() const override { return "VillageBuildingMinArea"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_VILLAGEBUILDINGMINAREA_HPP__
