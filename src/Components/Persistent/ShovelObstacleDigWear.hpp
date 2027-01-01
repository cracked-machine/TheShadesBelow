#ifndef SRC_COMPONENTS_PERSISTENT_SHOVELOBSTACLEDIGWEAR_HPP__
#define SRC_COMPONENTS_PERSISTENT_SHOVELOBSTACLEDIGWEAR_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Wear the shovel takes each time it hits an obstacle.
struct ShovelObstacleDigWear : public BasePersistentScalar<float>
{
  //! @brief Construct with an initial wear amount and optional min/max bounds.
  //! @param value initial wear amount
  //! @param min_value minimum allowed wear amount
  //! @param max_value maximum allowed wear amount
  ShovelObstacleDigWear( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "ShovelObstacleDigWear"
  [[nodiscard]] std::string class_name() const override { return "ShovelObstacleDigWear"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_SHOVELOBSTACLEDIGWEAR_HPP__
