#ifndef SRC_COMPONENTS_UNIVERSITY_APPARATUSDAMP_HPP__
#define SRC_COMPONENTS_UNIVERSITY_APPARATUSDAMP_HPP__

#include <entt/entity/entity.hpp>

namespace Game::Cmp::University
{

//! @brief Marks a Cmp::GraveDampCell released by a running apparatus (Cmp::University::ApparatusConfig::Effect::DAMP),
//!        rather than by a grave. Sys::UniversityApparatusSystem spreads, ages and destroys these cells itself, and only
//!        they decide who its damage ticks hit. See Factory::University::add_apparatus_damp().
struct ApparatusDamp
{
  //! @brief The Cmp::University::Apparatus root entity that released it.
  entt::entity apparatus{ entt::null };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_APPARATUSDAMP_HPP__
