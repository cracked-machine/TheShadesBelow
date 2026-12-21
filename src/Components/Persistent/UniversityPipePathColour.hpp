#ifndef SRC_COMPONENTS_PERSISTENT_UNIVERSITYPIPEPATHCOLOUR_HPP__
#define SRC_COMPONENTS_PERSISTENT_UNIVERSITYPIPEPATHCOLOUR_HPP__

#include <Components/Persistent/BasePersistentColour.hpp>

namespace Game::Cmp::Persist
{

//! @brief Colour of the university's pipes lines (Cmp::University::LeverPath) until one is selected. See UniversityLeverSystem.
class UniversityPipePathColour : public BasePersistentColour
{
public:
  //! @brief Construct with the default sf::Color (transparent black), set from res/json/persist.json.
  UniversityPipePathColour()
      : BasePersistentColour( "UniversityPipePathColour" )
  {
  }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_UNIVERSITYPIPEPATHCOLOUR_HPP__
