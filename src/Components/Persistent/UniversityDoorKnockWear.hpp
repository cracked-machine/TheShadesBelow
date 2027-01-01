#ifndef SRC_COMPONENTS_PERSISTENT_UNIVERSITYDOORKNOCKWEAR_HPP__
#define SRC_COMPONENTS_PERSISTENT_UNIVERSITYDOORKNOCKWEAR_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Wear removed from a closed university room door (Cmp::University::WearLevel) each time an NPC knocks on it. See
//! Sys::UniversityRoomDoorSystem.
class UniversityDoorKnockWear : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  UniversityDoorKnockWear( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "UniversityDoorKnockWear"
  [[nodiscard]] std::string class_name() const override { return "UniversityDoorKnockWear"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_UNIVERSITYDOORKNOCKWEAR_HPP__
