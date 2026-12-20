#ifndef SRC_COMPONENTS_UNIVERSITY_WALL_HPP__
#define SRC_COMPONENTS_UNIVERSITY_WALL_HPP__

namespace Game::Cmp::University
{

//! @brief Tags a university building wall (a world tile made into an obstacle by Sys::ProcGen::UniversityBuildingGenerator).
//! @details Used by Utils::Sight so Watchman searchlights can't see through the walls.
struct Wall
{
};

//! @brief Tags the cap drawn in the cell above a university building wall, see Cmp::University::Wall.
//! @details Caps don't block the searchlight, but it must not be drawn over them (Utils::Sight::collect_caps()).
struct WallCap
{
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_WALL_HPP__
