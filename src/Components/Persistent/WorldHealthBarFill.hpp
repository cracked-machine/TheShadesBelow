#ifndef SRC_COMPONENTS_PERSISTENT_WORLDHEALTHBARFILL_HPP__
#define SRC_COMPONENTS_PERSISTENT_WORLDHEALTHBARFILL_HPP__

#include <Components/Persistent/BasePersistentColour.hpp>

namespace Game::Cmp::Persist
{

//! @brief Fill colour of the health/wear bars drawn over damaged plants, NPCs, worn doors and rotting world items.
//! See HudOverlaySystem::render_world_health_bars().
class WorldHealthBarFill : public BasePersistentColour
{
public:
  //! @brief Construct with the default sf::Color (transparent black), set from res/json/persist.json.
  WorldHealthBarFill()
      : BasePersistentColour( "WorldHealthBarFill" )
  {
  }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_WORLDHEALTHBARFILL_HPP__
