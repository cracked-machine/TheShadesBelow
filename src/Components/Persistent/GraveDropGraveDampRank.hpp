#ifndef SRC_COMPONENTS_PERSISTENT_GRAVEDROPGRAVEDAMPRANK_HPP__
#define SRC_COMPONENTS_PERSISTENT_GRAVEDROPGRAVEDAMPRANK_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Rank of the GraveDamp grave consequence on the drop line, 0 = worst and 100 = best; -1 removes it from the line.
//! Equal values share a band. See Cmp::Grave::Consequence. Applied at level gen.
class GraveDropGraveDampRank : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial line value and optional min/max bounds.
  //! @param value initial line value
  //! @param min_value minimum allowed line value
  //! @param max_value maximum allowed line value
  GraveDropGraveDampRank( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "GraveDropGraveDampRank"
  [[nodiscard]] std::string class_name() const override { return "GraveDropGraveDampRank"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_GRAVEDROPGRAVEDAMPRANK_HPP__
