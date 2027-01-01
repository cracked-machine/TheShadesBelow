#ifndef SRC_COMPONENTS_PERSISTENT_UNIVERSITYMAINROOMMAXCOUNT_HPP__
#define SRC_COMPONENTS_PERSISTENT_UNIVERSITYMAINROOMMAXCOUNT_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Maximum count of each university main room type (Cmp::University::ElectricalLab, Cmp::University::MechanicalLab,
//! Cmp::University::AdminOffice). See ProcGen::UniversityBuildingGenerator::generate().
class UniversityMainRoomMaxCount : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  UniversityMainRoomMaxCount( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "UniversityMainRoomMaxCount"
  [[nodiscard]] std::string class_name() const override { return "UniversityMainRoomMaxCount"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_UNIVERSITYMAINROOMMAXCOUNT_HPP__
