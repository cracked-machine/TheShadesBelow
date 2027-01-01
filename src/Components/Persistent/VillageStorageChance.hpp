#ifndef SRC_COMPONENTS_PERSISTENT_VILLAGESTORAGECHANCE_HPP__
#define SRC_COMPONENTS_PERSISTENT_VILLAGESTORAGECHANCE_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Percent chance that a village building's wall item is storage (always holds gold, see Sys::VillageStorageSystem).
//! Otherwise it is a pot (Cmp::Persist::VillagePotChance) or furniture (never holds anything).
//! See Sys::ProcGen::VillagePropGenerator::furnish_buildings().
class VillageStorageChance : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  VillageStorageChance( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "VillageStorageChance"
  [[nodiscard]] std::string class_name() const override { return "VillageStorageChance"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_VILLAGESTORAGECHANCE_HPP__
