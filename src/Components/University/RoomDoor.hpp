#ifndef SRC_COMPONENTS_UNIVERSITY_ROOMDOOR_HPP__
#define SRC_COMPONENTS_UNIVERSITY_ROOMDOOR_HPP__

#include <SFML/System/Vector2.hpp>
#include <Systems/Stores/StoreKey.hpp>
#include <entt/entity/entity.hpp>

#include <cstddef>

namespace Game::Cmp::University
{

//! @brief A door in a generated room's doorway (Cmp::University::Room), on its own entity with a Cmp::Position and a
//!        Cmp::University::WearLevel. Placed open or closed at random by Sys::ProcGen::UniversityBuildingGenerator.
//! @details The player opens and closes it (Sys::UniversityRoomDoorSystem). Closed, it is a blocking obstacle drawn with
//!          "sprite.university.door": NPCs knock it down, but the Watchmen's searchlights shine through it. Open, it is
//!          neither. See Factory::UniversityDoor.
struct RoomDoor
{

  static constexpr sf::Vector2f kRenderOffset{ 0.f, -5.f };
  //! @brief Whether the door is open.
  bool open{ true };
  //! @brief "sprite.university.door" index drawn while closed, for the wall of its room it is in: see
  //!        Cmp::University::ObjectiveDoor::sprite_for().
  std::size_t sprite_idx{ 0 };
  //! @brief The key for spritesheet.json
  Sys::SpriteKey sprite_key;
  //! @brief The world tile (Cmp::WorldTile) under the door: what the NPC navmeshes hold at the door's cell, so the cell
  //!        stays walkable for them once the door itself is gone.
  entt::entity tile{ entt::null };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_ROOMDOOR_HPP__
