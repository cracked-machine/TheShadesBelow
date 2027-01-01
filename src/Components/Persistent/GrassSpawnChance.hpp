#ifndef SRC_COMPONENTS_PERSISTENT_GRASSSPAWNCHANCE_HPP__
#define SRC_COMPONENTS_PERSISTENT_GRASSSPAWNCHANCE_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Chance (percent) that each free open-ground graveyard cell gets grass. See LevelGenerator::gen_grass().
class GrassSpawnChance : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial value (percent) and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  GrassSpawnChance( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "GrassSpawnChance"
  [[nodiscard]] std::string class_name() const override { return "GrassSpawnChance"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_GRASSSPAWNCHANCE_HPP__
