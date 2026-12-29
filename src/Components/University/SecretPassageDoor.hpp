#ifndef SRC_COMPONENTS_UNIVERSITY_SECRETPASSAGEDOOR_HPP__
#define SRC_COMPONENTS_UNIVERSITY_SECRETPASSAGEDOOR_HPP__

#include <entt/entity/entity.hpp>

#include <cstddef>

namespace Game::Cmp::University
{

//! @brief A door of a Cmp::University::SecretPassage: a blocking "sprite.university.building.secret.main" tile with
//!        a "sprite.university.building.secret.cap" in the cell above, disguised as a building wall, until its end opens
//!        (see Factory::University::open_secret_end()). It stays tagged once open, on the now floor cell, so the E press
//!        that unlocked it doesn't also drop the held item (see Sys::InventorySystem::swap_inventory()); check its end's
//!        Cmp::University::SecretPassage::End::open before acting on it.
struct SecretPassageDoor
{
  //! @brief The Cmp::University::SecretPassage entity.
  entt::entity passage{ entt::null };
  //! @brief Index of its end in SecretPassage::ends.
  std::size_t end{ 0 };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_SECRETPASSAGEDOOR_HPP__
