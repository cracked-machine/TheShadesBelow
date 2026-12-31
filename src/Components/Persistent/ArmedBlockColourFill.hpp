#ifndef SRC_COMPONENTS_PERSISTENT_ARMEDBLOCKCOLOURFILL_HPP__
#define SRC_COMPONENTS_PERSISTENT_ARMEDBLOCKCOLOURFILL_HPP__

#include <Components/Persistent/BasePersistentColour.hpp>

namespace Game::Cmp::Persist
{

//! @brief Fill colour used to render armed bomb obstacle blocks.
class ArmedBlockColourFill : public BasePersistentColour
{
public:
  //! @brief Construct with the default sf::Color (transparent black), set from res/json/persist.json.
  ArmedBlockColourFill()
      : BasePersistentColour( "ArmedBlockColourFill" )
  {
  }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_ARMEDBLOCKCOLOURFILL_HPP__
