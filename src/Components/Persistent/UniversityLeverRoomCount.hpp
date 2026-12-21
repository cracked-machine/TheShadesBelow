#ifndef SRC_COMPONENTS_PERSISTENT_UNIVERSITYLEVERROOMCOUNT_HPP__
#define SRC_COMPONENTS_PERSISTENT_UNIVERSITYLEVERROOMCOUNT_HPP__

#include <Components/Persistent/BasePersistent.hpp>
namespace Game::Cmp::Persist
{

//! @brief Number of university rooms with a lever or chest and a line to it from the central door, split between the pipes,
//!        wires and admin groups. Fewer are placed if no more fit. See ProcGen::UniversityLeverRouter.
class UniversityLeverRoomCount : public BasePersistent<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  UniversityLeverRoomCount( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistent<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "UniversityLeverRoomCount"
  [[nodiscard]] std::string class_name() const override { return "UniversityLeverRoomCount"; }
  //! @brief Get the human-readable detail/description text (currently unset).
  //! @return std::string empty detail string
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_UNIVERSITYLEVERROOMCOUNT_HPP__
