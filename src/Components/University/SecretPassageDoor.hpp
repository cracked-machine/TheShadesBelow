#ifndef SRC_COMPONENTS_UNIVERSITY_SECRETPASSAGEDOOR_HPP__
#define SRC_COMPONENTS_UNIVERSITY_SECRETPASSAGEDOOR_HPP__

#include <entt/entity/entity.hpp>

#include <cstddef>

namespace Game::Cmp::University
{

//! @brief A closed door of a Cmp::University::SecretPassage: a blocking "sprite.university.building.secret.main" tile with
//!        a "sprite.university.building.secret.cap" in the cell above, disguised as a building wall. Removed when its end
//!        opens, see Factory::University::open_secret_end().
struct SecretPassageDoor
{
  //! @brief The Cmp::University::SecretPassage entity.
  entt::entity passage{ entt::null };
  //! @brief Index of its end in SecretPassage::ends.
  std::size_t end{ 0 };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_SECRETPASSAGEDOOR_HPP__
