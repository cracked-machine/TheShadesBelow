#ifndef SRC_COMPONENTS_PERSISTENT_UNIVERSITYCORRIDOREXTRALINKS_HPP__
#define SRC_COMPONENTS_PERSISTENT_UNIVERSITYCORRIDOREXTRALINKS_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Extra corridors added on top of the university's spanning tree to make loops, as a percentage of the corridor hub
//! count. See ProcGen::UniversityBuildingGenerator::generate().
class UniversityCorridorExtraLinks : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  UniversityCorridorExtraLinks( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "UniversityCorridorExtraLinks"
  [[nodiscard]] std::string class_name() const override { return "UniversityCorridorExtraLinks"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_UNIVERSITYCORRIDOREXTRALINKS_HPP__
