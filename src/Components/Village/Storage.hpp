#ifndef SRC_COMPONENTS_VILLAGE_STORAGE_HPP__
#define SRC_COMPONENTS_VILLAGE_STORAGE_HPP__

namespace Game::Cmp::Village
{

//! @brief A blocking storage item ("sprite.village.interior.storage") along a village building's inner wall.
//! @details Always holds gold. Also a Cmp::LootContainer, so it can be smashed like a pot (shovel, arrows, bombs) as well
//!          as opened with E while facing it; either way Sys::VillageStorageSystem replaces it with a gold loot drop.
//!          Sys::LootSystem leaves it alone.
struct Storage
{
};

} // namespace Game::Cmp::Village

#endif // SRC_COMPONENTS_VILLAGE_STORAGE_HPP__
