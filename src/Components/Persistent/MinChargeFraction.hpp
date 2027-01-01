#ifndef SRC_COMPONENTS_PERSISTENT_MINCHARGEFRACTION_HPP__
#define SRC_COMPONENTS_PERSISTENT_MINCHARGEFRACTION_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Shortest fraction of the origin->mouse distance a bow shot or thrown item travels, on the briefest charge.
struct MinChargeFraction : public BasePersistentScalar<float>
{
  //! @brief Construct with an initial fraction and optional min/max bounds.
  //! @param value initial fraction
  //! @param min_value minimum allowed fraction
  //! @param max_value maximum allowed fraction
  MinChargeFraction( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "MinChargeFraction"
  [[nodiscard]] std::string class_name() const override { return "MinChargeFraction"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_MINCHARGEFRACTION_HPP__
