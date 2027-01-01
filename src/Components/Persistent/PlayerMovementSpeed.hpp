#ifndef SRC_COMPONENTS_PERSISTENT_PLAYERMOVEMENTSPEED_HPP__
#define SRC_COMPONENTS_PERSISTENT_PLAYERMOVEMENTSPEED_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Persistent setting for the player character's base movement speed.
class PlayerMovementSpeed : public BasePersistentScalar<float>
{
public:
  //! @brief Construct a new PlayerMovementSpeed object.
  //! @param value Initial movement speed value.
  //! @param min_value Minimum allowed movement speed value.
  //! @param max_value Maximum allowed movement speed value.
  PlayerMovementSpeed( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Returns the class name used for identification and JSON serialization.
  //! @return std::string The class name.
  [[nodiscard]] std::string class_name() const override { return "PlayerMovementSpeed"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_PLAYERMOVEMENTSPEED_HPP__
