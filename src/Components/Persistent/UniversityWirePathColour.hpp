#ifndef SRC_COMPONENTS_PERSISTENT_UNIVERSITYWIREPATHCOLOUR_HPP__
#define SRC_COMPONENTS_PERSISTENT_UNIVERSITYWIREPATHCOLOUR_HPP__

#include <Components/Persistent/BasePersistentColour.hpp>

namespace Game::Cmp::Persist
{

//! @brief Colour of the university's wires lines (Cmp::University::LeverPath) until one is selected. See UniversityLeverSystem.
class UniversityWirePathColour : public BasePersistentColour
{
public:
  //! @brief Construct with the default sf::Color (transparent black), set from res/json/persist.json.
  UniversityWirePathColour()
      : BasePersistentColour( "UniversityWirePathColour" )
  {
  }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_UNIVERSITYWIREPATHCOLOUR_HPP__
