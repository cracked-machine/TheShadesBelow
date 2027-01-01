#ifndef SRC_COMPONENTS_PERSISTENT_LAVAFIREBALLDAMAGE_HPP__
#define SRC_COMPONENTS_PERSISTENT_LAVAFIREBALLDAMAGE_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Damage dealt to the player by each lava fireball hit.
class LavaFireballDamage : public BasePersistentScalar<uint8_t>
{
public:
  //! @brief Construct the lava fireball damage setting.
  //! @param value Initial damage amount.
  //! @param min_value Minimum allowed value (ImGui slider bound).
  //! @param max_value Maximum allowed value (ImGui slider bound).
  LavaFireballDamage( uint8_t value = 0, uint8_t min_value = 0, uint8_t max_value = 0 )
      : BasePersistentScalar<uint8_t>( value, min_value, max_value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "LavaFireballDamage"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_LAVAFIREBALLDAMAGE_HPP__
