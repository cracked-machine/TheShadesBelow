#ifndef SRC_SYSTEMS_UNIVERSITYROOMDOORSYSTEM_HPP__
#define SRC_SYSTEMS_UNIVERSITYROOMDOORSYSTEM_HPP__

#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/System/Time.hpp>

namespace Game::Events
{
struct PlayerActionEvent;
}

namespace Game::Sys
{

//! @brief The doors of the university's generated rooms (Cmp::University::RoomDoor), placed by
//!        ProcGen::UniversityBuildingGenerator.
//! @details The player opens and closes a door they are next to by left clicking it, facing it or not. A Watchman tracking the player that is stopped
//! by a closed door (see Utils::Npc::pathfind_toward())
//!          knocks on it with "door_banging" every Cmp::University::WearLevel::kKnockInterval, each knock taking
//!          Cmp::Persist::UniversityDoorKnockWear off the door's Cmp::University::WearLevel. The door keeps its wear between
//!          knocks, and once worn through it is destroyed with "door_breaking" (cutting off "door_banging"), leaving the
//!          doorway open for good.
class UniversityRoomDoorSystem : public BaseSystem
{
public:
  //! @brief Construct a new UniversityRoomDoorSystem object
  UniversityRoomDoorSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Set the scene-owned grids that the doors are synced to.
  //! @param npc_navmesh Generic NPC navmesh: an open or destroyed door's cell is walkable on it, a closed one's isn't.
  //! @param reserved_sm Scene structures: holds the closed doors.
  void init( const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &reserved_sm );

  //! @brief Knock on the closed doors the Watchmen are stopped at, and destroy the worn through ones.
  void update( sf::Time dt );

  //! @brief The room door under the mouse, if the player is near it (see Utils::Player::is_player_near()), else
  //!        entt::null: the door a left click opens or closes.
  [[nodiscard]] static entt::entity clickable_door( entt::registry &reg, const sf::RenderWindow &window );

private:
  //! @brief Open or close the door under the mouse on Events::PlayerActionEvent::GameActions::TOGGLE_DOOR.
  void on_player_action( const Events::PlayerActionEvent &event );

  //! @brief Whether an NPC is knocking on a closed door: a Watchman tracking the player (by sight or by footprints),
  //!        standing still in the next cell and facing it.
  [[nodiscard]] bool is_knocked( entt::entity door ) const;

  //! @brief One knock on a door: wear it down, with a sound and a damage popup.
  void knock( entt::entity door );

  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_npc_navmesh;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_UNIVERSITYROOMDOORSYSTEM_HPP__
