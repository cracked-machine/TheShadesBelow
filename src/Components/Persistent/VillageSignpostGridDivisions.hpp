#ifndef SRC_COMPONENTS_PERSISTENT_VILLAGESIGNPOSTGRIDDIVISIONS_HPP__
#define SRC_COMPONENTS_PERSISTENT_VILLAGESIGNPOSTGRIDDIVISIONS_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief The village map is divided into this many sections per side (a grid of N x N sections), each holding at most one
//! signpost pointing to the university. See Sys::VillageSignpostSystem::plan().
class VillageSignpostGridDivisions : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  VillageSignpostGridDivisions( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "VillageSignpostGridDivisions"
  [[nodiscard]] std::string class_name() const override { return "VillageSignpostGridDivisions"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_VILLAGESIGNPOSTGRIDDIVISIONS_HPP__
