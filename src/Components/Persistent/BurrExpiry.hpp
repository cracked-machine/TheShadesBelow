#ifndef SRC_COMPONENTS_PERSISTENT_BURREXPIRY_HPP__
#define SRC_COMPONENTS_PERSISTENT_BURREXPIRY_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Seconds a thrown burr stays stuck to an NPC or obstacle before it expires.
struct BurrExpiry : public BasePersistentScalar<float>
{
  //! @brief Construct with an initial expiry time and optional min/max bounds.
  //! @param value initial expiry time, in seconds
  //! @param min_value minimum allowed expiry time
  //! @param max_value maximum allowed expiry time
  BurrExpiry( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "BurrExpiry"
  [[nodiscard]] std::string class_name() const override { return "BurrExpiry"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_BURREXPIRY_HPP__
