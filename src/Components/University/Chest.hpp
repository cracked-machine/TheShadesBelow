#ifndef SRC_COMPONENTS_UNIVERSITY_CHEST_HPP__
#define SRC_COMPONENTS_UNIVERSITY_CHEST_HPP__

namespace Game::Cmp::University
{

//! @brief A "sprite.university.chest" in an admin office (Cmp::University::AdminOffice). Only the one whose Cmp::University::LeverPath is selected holds
//!        the "item.theatrekey" that opens the authored room's doors (Cmp::University::ObjectiveDoor); the others do nothing. Placed
//!        by Sys::ProcGen::UniversityBuildingGenerator and opened via Sys::UniversityLeverSystem.
struct Chest
{
  //! @brief Whether it has given up its key. The chest itself is then gone, but this stays on its cell so that the key
  //!        press that opened it, still held on the next frame, doesn't also drop the held item. See
  //!        Sys::InventorySystem::swap_inventory().
  bool opened{ false };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_CHEST_HPP__
