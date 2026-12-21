#ifndef SRC_COMPONENTS_PERSISTENT_UNIVERSITYADMINPATHCOLOUR_HPP__
#define SRC_COMPONENTS_PERSISTENT_UNIVERSITYADMINPATHCOLOUR_HPP__

#include <Components/Persistent/BasePersistentColour.hpp>

namespace Game::Cmp::Persist
{

//! @brief Colour of the university's admin lines (Cmp::University::LeverPath) until one is selected. See UniversityLeverSystem.
class UniversityAdminPathColour : public BasePersistentColour
{
public:
  //! @brief Construct with the default sf::Color (transparent black), set from res/json/persist.json.
  UniversityAdminPathColour()
      : BasePersistentColour( "UniversityAdminPathColour" )
  {
  }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_UNIVERSITYADMINPATHCOLOUR_HPP__
