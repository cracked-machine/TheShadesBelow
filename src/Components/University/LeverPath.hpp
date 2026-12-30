#ifndef SRC_COMPONENTS_UNIVERSITY_LEVERPATH_HPP__
#define SRC_COMPONENTS_UNIVERSITY_LEVERPATH_HPP__

#include <Components/Player/Doglegs.hpp>

#include <SFML/Graphics/PrimitiveType.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/System/Time.hpp>
#include <entt/entity/entity.hpp>

#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace Game::Cmp::University
{

//! @brief A stretch of line on the floor between the authored room's central door and the levers (Cmp::University::Lever)
//!        and chests (Cmp::University::Chest).
//! @details Each group of rooms has a main path from the door, in pieces as it may fork, and a branch off it per room. Routed by
//!          Sys::ProcGen::UniversityLeverRouter, built by Sys::UniversityLeverSystem and drawn by Sys::RenderGameSystem.
struct LeverPath
{
  //! @brief Above the floor, below footprints, sprites and the visibility mask.
  static constexpr float kZOrder{ -12.f };
  //! @brief Once selected or open: also above the other lines, which start on the main path and would cover it there.
  static constexpr float kActiveZOrder{ -11.f };

  //! @brief What the rooms a line leads to have in common.
  enum class Group : std::uint8_t {
    //! @brief Rooms with a lever.
    PIPES,
    //! @brief Rooms with a lever.
    WIRES,
    //! @brief Rooms with a chest.
    ADMIN
  };

  //! @brief A group's name, for the log.
  [[nodiscard]] static constexpr std::string_view group_name( Group group )
  {
    switch ( group )
    {
      case Group::PIPES:
        return "pipes";
      case Group::WIRES:
        return "wires";
      case Group::ADMIN:
        return "admin";
    }
    return "unknown";
  }

  //! @brief Z-order step between the groups, so where lines of different groups cross one is drawn cleanly over the other.
  static constexpr float kGroupZStep{ 0.01f };

  //! @brief The z-order of a line of `group`: kZOrder, or kActiveZOrder once selected or open, offset per group.
  [[nodiscard]] static constexpr float z_order( Group group, bool active )
  {
    return ( active ? kActiveZOrder : kZOrder ) + ( kGroupZStep * static_cast<float>( group ) );
  }

  //! @brief What the player has done with the lever or chest this line leads to. A main path piece has the state of
  //!        the selected branch it leads to (see main_path), else UNSELECTED.
  enum class State : std::uint8_t {
    //! @brief The lever or chest does nothing (yet).
    UNSELECTED,
    //! @brief The player has tried the door, and this leads to the lever or chest that opens it. A pulled lever's
    //!        line stays selected until its unlock delay is up (see unlock_in).
    SELECTED,
    //! @brief The lever has been pulled, or the chest has been opened.
    OPEN
  };

  //! @brief See Group.
  Group group{ Group::PIPES };
  //! @brief See State.
  State state{ State::UNSELECTED };
  //! @brief The lever or chest at the end of a branch, or entt::null if this is part of a main path.
  entt::entity target{ entt::null };
  //! @brief On a branch: the main path pieces from the door to where it leaves the main path, from the door's end. They
  //!        take its state when it is selected or opened. Empty on a main path piece, or if the group has no main path.
  std::vector<entt::entity> main_path;
  //! @brief Time left until the doors open, once the selected lever at the end of this branch is pulled (its
  //!        apparatus's unlock delay), else std::nullopt. Counted down by Sys::UniversityLeverSystem::update().
  std::optional<sf::Time> unlock_in;
  //! @brief The walkable route, from the door's end: its ends and corners, in world pixels.
  Cmp::Player::Doglegs::Dogleg dogleg;
  //! @brief Triangle list of the line, in world pixels.
  sf::VertexArray vertices{ sf::PrimitiveType::Triangles };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_LEVERPATH_HPP__
