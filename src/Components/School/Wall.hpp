#ifndef SRC_COMPONENTS_SCHOOL_WALL_HPP__
#define SRC_COMPONENTS_SCHOOL_WALL_HPP__

namespace Game::Cmp::School
{

//! @brief Tags a school building wall (a world tile made into an obstacle by Sys::ProcGen::SchoolBuildingGenerator).
//! @details Used by Utils::Sight so Watchman searchlights can't see through the walls.
struct Wall
{
};

//! @brief Tags the cap drawn in the cell above a school building wall, see Cmp::School::Wall.
//! @details Caps don't block the searchlight, but it must not be drawn over them (Utils::Sight::collect_caps()).
struct WallCap
{
};

} // namespace Game::Cmp::School

#endif // SRC_COMPONENTS_SCHOOL_WALL_HPP__
