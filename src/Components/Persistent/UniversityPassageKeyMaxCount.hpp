#ifndef SRC_COMPONENTS_PERSISTENT_UNIVERSITYPASSAGEKEYMAXCOUNT_HPP__
#define SRC_COMPONENTS_PERSISTENT_UNIVERSITYPASSAGEKEYMAXCOUNT_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Most passage key chests along the edges of each admin office. See ProcGen::UniversityBuildingGenerator::place_room_storage().
class UniversityPassageKeyMaxCount : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  UniversityPassageKeyMaxCount( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "UniversityPassageKeyMaxCount"
  [[nodiscard]] std::string class_name() const override { return "UniversityPassageKeyMaxCount"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_UNIVERSITYPASSAGEKEYMAXCOUNT_HPP__
