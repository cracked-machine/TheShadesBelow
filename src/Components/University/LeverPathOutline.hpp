#ifndef SRC_COMPONENTS_UNIVERSITY_LEVERPATHOUTLINE_HPP__
#define SRC_COMPONENTS_UNIVERSITY_LEVERPATHOUTLINE_HPP__

#include <Components/University/LeverPath.hpp>

#include <SFML/Graphics/PrimitiveType.hpp>
#include <SFML/Graphics/VertexArray.hpp>

namespace Game::Cmp::University
{

//! @brief The dark edge under every showing line (Cmp::University::LeverPath) of one group, as one shape.
//! @details Drawn just below the group's lines, so where they meet the edge of one never covers another: they merge.
//!          Lines of a later group are drawn over it, so where groups cross the crossing line keeps its edge. One per
//!          group, made by ProcGen::UniversityBuildingGenerator, built by Sys::UniversityLeverSystem and drawn by
//!          Sys::RenderGameSystem.
struct LeverPathOutline
{
  //! @brief The z-order of the outline of `group`: just below its lines (see LeverPath::z_order()).
  [[nodiscard]] static constexpr float z_order( LeverPath::Group group, bool active )
  {
    return LeverPath::z_order( group, active ) - ( LeverPath::kGroupZStep * 0.5f );
  }

  //! @brief The group whose lines this outlines.
  LeverPath::Group group{ LeverPath::Group::PIPES };
  //! @brief Triangle list of the outline, in world pixels.
  sf::VertexArray vertices{ sf::PrimitiveType::Triangles };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_LEVERPATHOUTLINE_HPP__
