#ifndef SRC_COMPONENTS_PERSISTENT_BLOODMINCHANCE_HPP__
#define SRC_COMPONENTS_PERSISTENT_BLOODMINCHANCE_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Lowest chance (percent) of an exhumed grave giving altar blood, however bad the player's luck.
//! See Cmp::Grave::Consequence. Also sizes the level's grave count for the worst case, see LevelGenerator.
class BloodMinChance : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial chance (percent) and optional min/max bounds.
  //! @param value initial chance (percent)
  //! @param min_value minimum allowed chance (percent)
  //! @param max_value maximum allowed chance (percent)
  BloodMinChance( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "BloodMinChance"
  [[nodiscard]] std::string class_name() const override { return "BloodMinChance"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_BLOODMINCHANCE_HPP__
