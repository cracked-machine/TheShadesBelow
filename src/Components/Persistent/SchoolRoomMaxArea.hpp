#ifndef SRC_COMPONENTS_PERSISTENT_SCHOOLROOMMAXAREA_HPP__
#define SRC_COMPONENTS_PERSISTENT_SCHOOLROOMMAXAREA_HPP__

#include <Components/Persistent/BasePersistent.hpp>
namespace Game::Cmp::Persist
{

//! @brief Maximum school room area, in grid cells. Larger leftover spaces are split by partition walls until every piece fits. See ProcGen::SchoolBuildingGenerator::generate().
class SchoolRoomMaxArea : public BasePersistent<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  SchoolRoomMaxArea( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistent<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "SchoolRoomMaxArea"
  [[nodiscard]] std::string class_name() const override { return "SchoolRoomMaxArea"; }
  //! @brief Get the human-readable detail/description text (currently unset).
  //! @return std::string empty detail string
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_SCHOOLROOMMAXAREA_HPP__
