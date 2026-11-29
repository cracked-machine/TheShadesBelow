#ifndef SRC_COMPONENTS_VILLAGE_PATH_HPP__
#define SRC_COMPONENTS_VILLAGE_PATH_HPP__

namespace Game::Cmp::Village
{

//! @brief Tags a generated village pathway cell, see Sys::ProcGen::VillagePathwayGenerator.
//! @details The entity is also a Cmp::PathTile (flat, walkable ground items may be dropped on) and is in the
//!          scene's reserved grid so later procgen won't repurpose it.
struct Path
{
};

} // namespace Game::Cmp::Village

#endif // SRC_COMPONENTS_VILLAGE_PATH_HPP__
