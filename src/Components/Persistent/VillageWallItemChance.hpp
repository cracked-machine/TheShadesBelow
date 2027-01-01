#ifndef SRC_COMPONENTS_PERSISTENT_VILLAGEWALLITEMCHANCE_HPP__
#define SRC_COMPONENTS_PERSISTENT_VILLAGEWALLITEMCHANCE_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Percent chance that each eligible cell along a village building's inner wall gets a wall item: storage, a pot or furniture (see
//! Cmp::Persist::VillageStorageChance, Cmp::Persist::VillagePotChance). See Sys::ProcGen::VillagePropGenerator::furnish_buildings().
class VillageWallItemChance : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  VillageWallItemChance( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "VillageWallItemChance"
  [[nodiscard]] std::string class_name() const override { return "VillageWallItemChance"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_VILLAGEWALLITEMCHANCE_HPP__
