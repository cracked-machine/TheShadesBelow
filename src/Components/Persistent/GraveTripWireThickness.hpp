#ifndef SRC_COMPONENTS_PERSISTENT_GRAVETRIPWIRETHICKNESS_HPP__
#define SRC_COMPONENTS_PERSISTENT_GRAVETRIPWIRETHICKNESS_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Thickness (world pixels) grave trip wires are drawn at. See RenderGameSystem::render_trip_wire().
class GraveTripWireThickness : public BasePersistentScalar<float>
{
public:
  //! @brief Construct with an initial value (world pixels) and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  GraveTripWireThickness( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "GraveTripWireThickness"
  [[nodiscard]] std::string class_name() const override { return "GraveTripWireThickness"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_GRAVETRIPWIRETHICKNESS_HPP__
