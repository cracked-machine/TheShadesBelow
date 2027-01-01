#ifndef SRC_COMPONENTS_PERSISTENT_WHIRLPOOLMAXCOUNT_HPP__
#define SRC_COMPONENTS_PERSISTENT_WHIRLPOOLMAXCOUNT_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
#include <cstdint>

namespace Game::Cmp::Persist
{

//! @brief Maximum number of whirlpools placed in a Flooded crypt (see Sys::CryptSystem::add_whirlpools()). Fewer are
//! placed when the map has no room for more.
class WhirlpoolMaxCount : public BasePersistentScalar<uint16_t>
{
public:
  //! @brief Construct a new WhirlpoolMaxCount object.
  //! @param value Initial maximum whirlpool count.
  //! @param min_value Minimum allowed value.
  //! @param max_value Maximum allowed value.
  WhirlpoolMaxCount( uint16_t value = 0, uint16_t min_value = 0, uint16_t max_value = 0 )
      : BasePersistentScalar<uint16_t>( value, min_value, max_value )
  {
  }

  //! @brief Returns the class name used for identification and JSON serialization.
  //! @return std::string The class name.
  [[nodiscard]] std::string class_name() const override { return "WhirlpoolMaxCount"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_WHIRLPOOLMAXCOUNT_HPP__
