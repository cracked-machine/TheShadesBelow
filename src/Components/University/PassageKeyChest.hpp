#ifndef SRC_COMPONENTS_UNIVERSITY_PASSAGEKEYCHEST_HPP__
#define SRC_COMPONENTS_UNIVERSITY_PASSAGEKEYCHEST_HPP__

namespace Game::Cmp::University
{

//! @brief A blocking "sprite.university.chest" on a world tile along the edge of an admin office, holding an
//!        "item.passagekey" for the secret passages (Cmp::University::SecretPassage). Unlike Cmp::University::Chest it has
//!        nothing to do with the lever lines. Opening it puts the key in the player's inventory and destroys it. Placed by
//!        Sys::ProcGen::UniversityBuildingGenerator (see Factory::University::create_passage_key_chest()) and opened via
//!        Sys::UniversitySecretPassageSystem.
struct PassageKeyChest
{
  //! @brief Whether it has given up its key. The chest itself is then gone, but this stays on its cell so that the key
  //!        press that opened it, still held on the next frame, doesn't also drop the held item. See
  //!        Sys::InventorySystem::swap_inventory().
  bool opened{ false };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_PASSAGEKEYCHEST_HPP__
