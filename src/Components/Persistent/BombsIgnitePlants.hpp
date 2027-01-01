#ifndef SRC_COMPONENTS_PERSISTENT_BOMBSIGNITEPLANTS_HPP__
#define SRC_COMPONENTS_PERSISTENT_BOMBSIGNITEPLANTS_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Whether bomb blasts set the plants they reach on fire, as if burnt with a torch.
//! @note Read by Sys::BombSystem as each blast cell detonates.
class BombsIgnitePlants : public BasePersistentScalar<bool>
{
public:
  //! @brief Construct the bombs ignite plants setting.
  //! @param value true to let bomb blasts ignite plants.
  BombsIgnitePlants( bool value = true )
      : BasePersistentScalar<bool>( value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "BombsIgnitePlants"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_BOMBSIGNITEPLANTS_HPP__
