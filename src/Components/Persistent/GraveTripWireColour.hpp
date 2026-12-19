#ifndef SRC_COMPONENTS_PERSISTENT_GRAVETRIPWIRECOLOUR_HPP__
#define SRC_COMPONENTS_PERSISTENT_GRAVETRIPWIRECOLOUR_HPP__

#include <Components/Persistent/BasePersistentColour.hpp>

namespace Game::Cmp::Persist
{

//! @brief Colour of the grave trip wire lines (Cmp::Grave::TripWire). See RenderGameSystem::render_trip_wire().
class GraveTripWireColour : public BasePersistentColour
{
public:
  //! @brief Construct with the default sf::Color (transparent black), set from res/json/persist.json.
  GraveTripWireColour()
      : BasePersistentColour( "GraveTripWireColour" )
  {
  }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_GRAVETRIPWIRECOLOUR_HPP__
