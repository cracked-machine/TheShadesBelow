#ifndef SRC_COMPONENTS_PERSISTENT_UNIVERSITYROOMMINAREA_HPP__
#define SRC_COMPONENTS_PERSISTENT_UNIVERSITYROOMMINAREA_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Minimum university room area, in grid cells. Leftover pieces of space smaller than this are walled in instead of becoming a room. See
//! ProcGen::UniversityBuildingGenerator::generate().
class UniversityRoomMinArea : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  UniversityRoomMinArea( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "UniversityRoomMinArea"
  [[nodiscard]] std::string class_name() const override { return "UniversityRoomMinArea"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_UNIVERSITYROOMMINAREA_HPP__
