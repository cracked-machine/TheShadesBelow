#ifndef SRC_SYSTEMS_UNIVERSITYLEVERSYSTEM_HPP__
#define SRC_SYSTEMS_UNIVERSITYLEVERSYSTEM_HPP__

#include <Components/Random.hpp>
#include <Components/University/LeverPath.hpp>
#include <Components/University/LeverPathSparks.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <Systems/ProcGen/DoglegMarkerSystem.hpp>

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Time.hpp>
#include <entt/entity/entity.hpp>

namespace Game::Events
{
struct PlayerActionEvent;
}

namespace Game::Sys
{

//! @brief The search for the way into the university's authored room.
//! @details Every main room holds a lever (Cmp::University::Lever) or a chest (Cmp::University::Chest). Lines lead to
//!          them from the central door (Cmp::University::LeverPath): one main path per group of rooms, with a branch per
//!          room. When the player tries that door (Events::UniversityDoorLockedEvent), a random branch is selected.
//!          Every lever can be pulled at any time, starting its room's apparatus (Cmp::University::Apparatus, run by
//!          Sys::UniversityApparatusSystem, which also resets the lever). Once a branch is selected every line off its
//!          route is hidden. Pulling the selected branch's lever makes its route spark once its apparatus has warmed up, and removes every
//!          Cmp::University::ObjectiveDoor once its apparatus's unlock delay is up. Its chest instead gives the player an
//!          "item.theatrekey", which opens the doors when held at the central door, and makes its route spark. The other
//!          chests do nothing. Placed by ProcGen::UniversityBuildingGenerator.
class UniversityLeverSystem : public ProcGen::DoglegMarkerSystem
{
public:
  //! @brief Construct a new UniversityLeverSystem object
  UniversityLeverSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Set the scene-owned grids that opened doors are synced to, and build the lines to the levers and chests.
  //! @param npc_navmesh Generic NPC navmesh: opened doorway cells and the opened chest's cell are added to it.
  //! @param reserved_sm Scene structures: opened doors and the opened chest are removed from it.
  void init( const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &reserved_sm );

  //! @brief Open the pulled selected lever's route once its apparatus has warmed up, spark the open route, and count
  //!        down the lever's unlock delay (Cmp::University::LeverPath::unlock_in), then open the doors.
  void update( sf::Time dt );

private:
  //! @brief Try the central door, the levers and the chests when the player activates.
  void on_player_action( const Events::PlayerActionEvent &event );

  //! @brief If the player is facing the locked central door, open the doors if they hold the key (using it up). Otherwise
  //!        select a branch and raise Events::UniversityDoorLockedEvent.
  void try_door();

  //! @brief Select a random branch, unless one already is.
  void select_path();

  //! @brief If the player is near a lever that isn't pulled, pull it: start its apparatus and, if it is the selected
  //!        branch's lever, start the countdown to opening the doors. Its route opens once the apparatus has warmed up
  //!        (see update()), or at once if it has none.
  void try_lever();

  //! @brief If the player is near the selected branch's chest, swap it for the key.
  void try_chest();

  //! @brief The selected branch, if the player is near its unopened chest. Else entt::null.
  [[nodiscard]] entt::entity selected_path_nearby();

  //! @brief Remove every door, making its cell walkable again.
  void open_doors();

  //! @brief Turn an obstacle (a door or chest) back into the plain, walkable world tile it was.
  void clear_tile( entt::entity tile_entt );

  //! @brief Set the state of a branch and of the main path pieces on its way to the door
  //!        (Cmp::University::LeverPath::main_path), then rebuild every line.
  void set_route_state( entt::entity branch_entt, Cmp::University::LeverPath::State state );

  //! @brief The line's color: its group's Cmp::Persist color.
  [[nodiscard]] sf::Color color_of( const Cmp::University::LeverPath &path_cmp );

  //! @brief Set a line's state and drawing order. Call rebuild_lines() after.
  void set_state( entt::entity path_entt, Cmp::University::LeverPath::State state );

  //! @brief Build every line in its group's color, and each group's outline (Cmp::University::LeverPathOutline). Once a
  //!        route is selected or open, the lines off it are hidden instead.
  void rebuild_lines();

  //! @brief Build the glow around an open branch and the main path pieces on its way to the door, as one strip, on
  //!        the branch (Cmp::University::LeverPath::glow_vertices).
  void build_route_glow( Cmp::University::LeverPath &branch_cmp );

  //! @brief Move and fade the sparks (Cmp::University::LeverPathSparks), spawn more on the open route, and lay them out.
  void update_sparks( sf::Time dt );

  //! @brief Spawn this frame's share of sparks on a line, if it is open and showing.
  void spawn_sparks( Cmp::University::LeverPath &path_cmp, Cmp::University::LeverPathSparks &sparks_cmp, sf::Time dt );

  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_npc_navmesh;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;
  //! @brief Where, how and how long each spark goes: each draw is scaled to the range it is used for.
  Cmp::RandomFloat m_spark_rng{ 0.f, 1.f };
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_UNIVERSITYLEVERSYSTEM_HPP__
