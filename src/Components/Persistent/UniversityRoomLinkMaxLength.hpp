#ifndef SRC_COMPONENTS_PERSISTENT_UNIVERSITYROOMLINKMAXLENGTH_HPP__
#define SRC_COMPONENTS_PERSISTENT_UNIVERSITYROOMLINKMAXLENGTH_HPP__

#include <Components/Persistent/BasePersistent.hpp>
namespace Game::Cmp::Persist
{

//! @brief Maximum length in cells of the corridors linking the unused sides of nearby university rooms through the leftover
//! space; 0 turns the links off. See ProcGen::UniversityBuildingGenerator::generate().
class UniversityRoomLinkMaxLength : public BasePersistent<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  UniversityRoomLinkMaxLength( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistent<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "UniversityRoomLinkMaxLength"
  [[nodiscard]] std::string class_name() const override { return "UniversityRoomLinkMaxLength"; }
  //! @brief Get the human-readable detail/description text (currently unset).
  //! @return std::string empty detail string
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_UNIVERSITYROOMLINKMAXLENGTH_HPP__
