#ifndef SRC_COMPONENTS_UNIVERSITY_DESK_HPP__
#define SRC_COMPONENTS_UNIVERSITY_DESK_HPP__

#include <entt/entity/entity.hpp>

namespace Game::Cmp::University
{

//! @brief A blocking "sprite.university.furniture.desk" on a world tile along the north, east or west edge of a main room.
//!        Placed by Sys::ProcGen::UniversityBuildingGenerator, see Factory::University::create_desk().
struct Desk
{
  //! @brief The Cmp::University::DeskDecoration entity on top of it (books or glassware), or entt::null for an empty desk.
  entt::entity decoration{ entt::null };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_DESK_HPP__
