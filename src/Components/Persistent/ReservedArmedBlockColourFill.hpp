#ifndef SRC_COMPONENTS_PERSISTENT_RESERVEDARMEDBLOCKCOLOURFILL_HPP__
#define SRC_COMPONENTS_PERSISTENT_RESERVEDARMEDBLOCKCOLOURFILL_HPP__

#include <Components/Persistent/BasePersistentColour.hpp>

namespace Game::Cmp::Persist
{

//! @brief Fill colour used to render visual-only armed blocks over reserved positions (Cmp::BlastMarker).
class ReservedArmedBlockColourFill : public BasePersistentColour
{
public:
  //! @brief Construct with the default sf::Color (transparent black), set from res/json/persist.json.
  ReservedArmedBlockColourFill()
      : BasePersistentColour( "ReservedArmedBlockColourFill" )
  {
  }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_RESERVEDARMEDBLOCKCOLOURFILL_HPP__
