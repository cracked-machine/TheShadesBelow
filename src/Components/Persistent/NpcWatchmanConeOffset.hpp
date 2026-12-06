#ifndef SRC_COMPONENTS_PERSISTENT_NPCWATCHMANCONEOFFSET_HPP__
#define SRC_COMPONENTS_PERSISTENT_NPCWATCHMANCONEOFFSET_HPP__

#include <Components/Persistent/BasePersistentVector2f.hpp>

namespace Game::Cmp::Persist
{

//! @brief Render offset (px; negative is left/up) of the Watchman searchlight cone's apex from the Watchman's centre.
class NpcWatchmanConeOffset : public BasePersistentVector2f
{
public:
  //! @brief Construct with a zero offset, set from res/json/persist.json.
  NpcWatchmanConeOffset()
      : BasePersistentVector2f( "NpcWatchmanConeOffset" )
  {
  }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_NPCWATCHMANCONEOFFSET_HPP__
