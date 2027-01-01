#ifndef SRC_COMPONENTS_PERSISTENT_SHOPMAXPRICE_HPP__
#define SRC_COMPONENTS_PERSISTENT_SHOPMAXPRICE_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
#include <cstdint>

namespace Game::Cmp::Persist
{

//! @brief Maximum price the shop can charge for a generated item.
class ShopMaxPrice : public BasePersistentScalar<uint8_t>
{
public:
  //! @brief Construct with an initial price and optional min/max bounds.
  //! @param value initial price value
  //! @param min_value minimum allowed price value
  //! @param max_value maximum allowed price value
  ShopMaxPrice( uint8_t value = 0, uint8_t min_value = 0, uint8_t max_value = 0 )
      : BasePersistentScalar<uint8_t>( value, min_value, max_value )
  {
  }

  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "ShopMaxPrice"
  [[nodiscard]] std::string class_name() const override { return "ShopMaxPrice"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_SHOPMAXPRICE_HPP__
