#ifndef SRC_SYSTEMS_THREATS_DRKNOXSYSTEM_HPP__
#define SRC_SYSTEMS_THREATS_DRKNOXSYSTEM_HPP__

#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

#include <entt/signal/fwd.hpp>

#include <deque>
#include <optional>

namespace Game::Events { struct TooltipClosedEvent; }

namespace Game::Sys
{

//! @brief Dr Knox's flight to the university, in the village scene.
//! @details On the first update with Dr Knox (Cmp::Npc::Drknox) present, he announces himself with a tooltip
//!          (Events::DrKnoxFleeEvent) that doesn't pause the game, and flees to the doorway of the building marked as the university
//!          (Cmp::Village::UniversityEntrance, see ProcGen::VillageBuildingGenerator::mark_university()) along the village paths only,
//!          passing through any Watchman in his way (see Utils::Npc::next_cells_occupied()), slightly faster than
//!          the player (Cmp::Persist::NpcDrKnoxSpeedMultiplier) and leaving footprints Watchmen ignore. From the
//!          announcement, both he and the player are held in place (Cmp::Player::MovementLock) for as long as the tooltip is shown (see
//!          set_head_start()). Once he is inside the building he despawns and the doorway opens: walking through it takes the player to the
//!          university scene. In the university scene, reaching Dr Knox in the final room confronts him (Events::DrKnoxConfrontedEvent): once its
//!          pausing tooltip ("drknox_confronted") closes, the player returns to the village, where the university doorway is closed for good (see
//!          close_university_entrance()).
class DrKnoxSystem : public BaseSystem
{
public:
  //! @brief Construct a new DrKnoxSystem object
  //! @param reg
  //! @param window
  //! @param sound_bank
  //! @param scenemanager_event_dispatcher Receives Events::SceneManagerEvent::Type::ENTER_UNIVERSITY and EXIT_UNIVERSITY.
  DrKnoxSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank, entt::dispatcher &scenemanager_event_dispatcher );

  //! @brief Set the navmeshes Dr Knox is tracked in and flees along.
  //! @param npc_navmesh The one Sys::NpcSystem moves him on, see Scene::m_generic_npc_navmesh.
  //! @param path_navmesh The village path and building floor cells he flees along, see
  //!        Factory::Pathfinding::create_village_watchman_navmesh().
  void init( const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &path_navmesh )
  {
    m_npc_navmesh = npc_navmesh;
    m_path_navmesh = path_navmesh;
  }

  //! @brief Start over for a new village: Dr Knox has yet to announce himself.
  void reset();

  //! @brief Set how long Dr Knox and the player are held in place once he is announced: as long as his tooltip is shown
  //! ("duration_s" of "drknox_flee" in res/json/tooltips.json).
  //! @param head_start
  void set_head_start( sf::Time head_start ) { m_head_start = head_start; }

  //! @brief Announce, then drive Dr Knox's flight, the player's head start, and the university doorway.
  //! @param dt Delta time since last update call
  void update( sf::Time dt );

  //! @brief In the university scene: confront Dr Knox (Events::DrKnoxConfrontedEvent) when the player reaches him. Raised
  //! again on every update the player is beside him until the "drknox_confronted" tooltip has closed, in case the
  //! tooltip couldn't be shown straight away.
  void check_confrontation();

  //! @brief Whether the player has walked into the university doorway, i.e. the village is being returned to from the university.
  [[nodiscard]] bool get_university_entered() const { return m_university_entered; }

  //! @brief Close the university doorway: the university can't be entered again.
  void close_university_entrance();

  //! @brief Top-left world pixel position of the cell just outside the university doorway, where the player comes out of
  //! the university. std::nullopt if there is no university.
  std::optional<sf::Vector2f> get_university_exit_px();

private:
  //! @brief Where Dr Knox is in his flight.
  enum class Phase {
    //! @brief Not yet seen: announce and set off on the next update.
    ANNOUNCE,
    //! @brief Running to the university.
    FLEE,
    //! @brief Inside the university, despawned.
    GONE
  };

  //! @brief Interval between flight pathfinding steps, as Sys::NpcSystem.
  static constexpr float kPathfindingInterval{ 0.10f };

  //! @brief Get the Dr Knox entity, or entt::null if there is none.
  entt::entity find_knox();

  //! @brief Get the building entity marked as the university (Cmp::Village::UniversityEntrance), or entt::null if there is none.
  entt::entity find_university();

  //! @brief Plan Dr Knox's route and hold him and the player in place for as long as his tooltip is shown.
  //! @param knox_entt
  void start_flee( entt::entity knox_entt );

  //! @brief Plan Dr Knox's whole flight up front (breadth-first, so it isn't cut short like A*'s node budget): along
  //! the village paths only (Cmp::Village::Path, doorways included), then into the university past its doorway. No other
  //! building's floor is used, so he never cuts through one. Leaves m_route empty if there is no such route.
  //! @param knox_entt
  //! @param university_entt
  void plan_route( entt::entity knox_entt, entt::entity university_entt );

  //! @brief Whether Dr Knox may step onto `cell`: a village path cell, or a floor cell inside the university.
  //! @param navmesh See m_path_navmesh.
  //! @param university_interior The university's interior cells.
  //! @param cell
  bool is_route_cell( const PathFinding::SpatialHashGrid &navmesh, const sf::IntRect &university_interior, sf::Vector2i cell );

  //! @brief Start Dr Knox's step onto `cell`, unless another NPC (bar a Watchman) is there.
  //! @param knox_entt
  //! @param cell An adjacent grid cell.
  //! @return true if he set off.
  bool step_to( entt::entity knox_entt, sf::Vector2i cell );

  //! @brief Release Dr Knox and the player once the tooltip's time has run out.
  //! @param dt
  void update_head_start( sf::Time dt );

  //! @brief Walk Dr Knox one step at a time along his planned route (see plan_route()) through the university doorway,
  //! dropping a footprint on every step, then despawn him once he is wholly inside the building. Without a route he
  //! pathfinds on m_npc_navmesh instead.
  //! @param dt
  void update_flee( sf::Time dt );

  //! @brief Drop a footprint (Cmp::Npc::NpcFootstep) where Dr Knox is standing, facing his direction of travel.
  //! @param knox_entt
  void add_footstep( entt::entity knox_entt );

  //! @brief Remove Dr Knox from the world and open the university doorway.
  //! @param knox_entt
  //! @param university_entt
  void despawn( entt::entity knox_entt, entt::entity university_entt );

  //! @brief Enter the university scene when the player walks into the open university doorway.
  void check_entrance_collision();

  //! @brief Return to the village once the "drknox_confronted" tooltip closes.
  //! @param event
  void on_tooltip_closed( const Events::TooltipClosedEvent &event );

  //! @brief Dr Knox's flight speed in grid cells per second (Cmp::Npc::LerpSpeed units): the player's current
  //! movement speed times Cmp::Persist::NpcDrKnoxSpeedMultiplier.
  float flee_speed();

  entt::dispatcher &m_scenemanager_event_dispatcher;

  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_npc_navmesh;

  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_path_navmesh;

  //! @brief Cells still to walk to the university, nearest first, see plan_route().
  std::deque<sf::Vector2i> m_route;

  Phase m_phase{ Phase::ANNOUNCE };

  //! @brief See set_head_start().
  sf::Time m_head_start{ sf::Time::Zero };

  //! @brief Time left before the player may move again; unset when the player isn't held.
  std::optional<sf::Time> m_head_start_remaining;

  //! @brief Rate-limits flight pathfinding to kPathfindingInterval.
  sf::Time m_pathfinding_timer{ sf::Time::Zero };

  //! @brief The player has walked into the university doorway: the scene change is queued.
  bool m_university_entered{ false };

  //! @brief The "drknox_confronted" tooltip has closed: the return to the village is queued.
  bool m_confronted{ false };
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_THREATS_DRKNOXSYSTEM_HPP__
