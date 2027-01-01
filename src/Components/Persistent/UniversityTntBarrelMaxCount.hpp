#ifndef SRC_COMPONENTS_PERSISTENT_UNIVERSITYTNTBARRELMAXCOUNT_HPP__
#define SRC_COMPONENTS_PERSISTENT_UNIVERSITYTNTBARRELMAXCOUNT_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Most TNT barrels along the edges of each electrical and mechanical lab. See ProcGen::UniversityBuildingGenerator::place_room_storage().
class UniversityTntBarrelMaxCount : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  UniversityTntBarrelMaxCount( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "UniversityTntBarrelMaxCount"
  [[nodiscard]] std::string class_name() const override { return "UniversityTntBarrelMaxCount"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_UNIVERSITYTNTBARRELMAXCOUNT_HPP__
