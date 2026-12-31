#ifndef SRC_COMPONENTS_PERSISTENT_INVENTORYWEARBARFILL_HPP__
#define SRC_COMPONENTS_PERSISTENT_INVENTORYWEARBARFILL_HPP__

#include <Components/Persistent/BasePersistentColour.hpp>

namespace Game::Cmp::Persist
{

//! @brief Fill colour of the wear bar drawn in each HUD inventory slot. See HudOverlaySystem::render_inventory_slot().
class InventoryWearBarFill : public BasePersistentColour
{
public:
  //! @brief Construct with the default sf::Color (transparent black), set from res/json/persist.json.
  InventoryWearBarFill()
      : BasePersistentColour( "InventoryWearBarFill" )
  {
  }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_INVENTORYWEARBARFILL_HPP__
