#ifndef SRC_COMPONENTS_UNIVERSITY_TNTBARREL_HPP__
#define SRC_COMPONENTS_UNIVERSITY_TNTBARREL_HPP__

namespace Game::Cmp::University
{

//! @brief A blocking "sprite.university.tntbarrel" on a world tile along the edge of an electrical or mechanical lab. Opening
//!        it puts an "item.bomb" in the player's inventory and destroys it. Placed by Sys::ProcGen::UniversityBuildingGenerator
//!        (see Factory::University::create_tnt_barrel()) and opened via Sys::UniversitySecretPassageSystem.
struct TntBarrel
{
  //! @brief Whether it has given up its bomb. The barrel itself is then gone, but this stays on its cell so that the key
  //!        press that opened it, still held on the next frame, doesn't also drop the held item. See
  //!        Sys::InventorySystem::swap_inventory().
  bool opened{ false };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_TNTBARREL_HPP__
