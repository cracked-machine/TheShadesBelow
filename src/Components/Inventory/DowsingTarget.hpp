#ifndef SRC_COMPONENTS_INVENTORY_DOWSINGTARGET_HPP__
#define SRC_COMPONENTS_INVENTORY_DOWSINGTARGET_HPP__

#include <SFML/System/Time.hpp>

namespace Game::Cmp::Inventory
{

//! @brief Marks a dowsing rod, carried with it between the world item and the player inventory slot. While the rod is
//! in the player inventory, DowsingGuideSystem sends red chevrons along a path from the player to each crypt entrance
//! in the graveyard (an L-shaped "dogleg") and to the unpulled lever in the crypt (the walkable route along the
//! passages).
struct DowsingTarget
{
  //! @brief Time since the chevron pulse last left the player. Advanced and reset by DowsingGuideSystem.
  sf::Time m_dowsing_pulse_time{ sf::Time::Zero };
};

} // namespace Game::Cmp::Inventory

#endif // SRC_COMPONENTS_INVENTORY_DOWSINGTARGET_HPP__
