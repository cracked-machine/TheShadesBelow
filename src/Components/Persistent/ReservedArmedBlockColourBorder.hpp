#ifndef SRC_COMPONENTS_PERSISTENT_RESERVEDARMEDBLOCKCOLOURBORDER_HPP__
#define SRC_COMPONENTS_PERSISTENT_RESERVEDARMEDBLOCKCOLOURBORDER_HPP__

#include <Components/Persistent/BasePersistentColour.hpp>

namespace Game::Cmp::Persist
{

//! @brief Border colour used to render visual-only armed blocks over reserved positions (Cmp::BlastMarker).
class ReservedArmedBlockColourBorder : public BasePersistentColour
{
public:
  //! @brief Construct with the default sf::Color (transparent black), set from res/json/persist.json.
  ReservedArmedBlockColourBorder()
      : BasePersistentColour( "ReservedArmedBlockColourBorder" )
  {
  }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_RESERVEDARMEDBLOCKCOLOURBORDER_HPP__
