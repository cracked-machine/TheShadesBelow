#ifndef SRC_SCENECONTROL_SCENES_UNIVERSITYSCENE_HPP__
#define SRC_SCENECONTROL_SCENES_UNIVERSITYSCENE_HPP__

#include <SceneControl/Events/ProcessUniversitySceneInputEvent.hpp>
#include <SceneControl/Scene.hpp>

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

#include <vector>

// clang-format off
namespace Game::Sys { class Store; }
namespace Game::Audio { class SoundBank; }
// clang-format on

namespace Game::Scene
{

//! @brief The university scene: the hand-authored res/scenes/university.json boundary, containing a procedurally generated
//! building of antechambers linked by corridors, with rooms filling the space around them (see
//! Sys::ProcGen::UniversityBuildingGenerator).
class UniversityScene : public Scene<Events::ProcessUniversitySceneInputEvent>
{
public:
  //! @brief Construct a new UniversityScene object
  //! @param sound_bank Shared sound bank used to play/stop university-related audio
  //! @param system_store Store of game systems the scene drives each update
  //! @param nav_event_dispatcher Used to notify the SceneInputRouter when new input events are available
  UniversityScene( Audio::SoundBank &sound_bank, Sys::Store &system_store, entt::dispatcher &nav_event_dispatcher )
      : Scene( nav_event_dispatcher ),
        m_sound_bank( sound_bank ),
        m_sys( system_store )
  {
  }

  //! @brief Builds the university from its scene data (walls, floor tiles), generates the building, builds the navmeshes and initializes persistent
  //! state
  void on_init() override;

  //! @brief Places the player at the start position on first spawn, starts the music and lights the player's torch if carried
  void on_enter() override;

  //! @brief Clears the registry and stops footstep audio
  void on_exit() override;

  //! @brief Get the name of the scene
  //! @return std::string "UniversityScene"
  [[nodiscard]] std::string get_name() const override
  {
    return "UniversityScene";
  }

  //! @brief Get the registry object owned by the scene
  //! @return entt::registry&
  entt::registry &registry() override;

protected:
  //! @brief Advances the player-related systems for one frame, renders the game and the HUD overlays
  //! @param dt The time elapsed since the last update
  void do_update( sf::Time dt ) override;

private:
  //! @brief Re-wires the scene's navmeshes into the systems that depend on them
  void reinit_navmesh();

  //! @brief Cells (pixels) Watchmen may spawn on: corridor, antechamber and room floor away from the spawn antechamber.
  //! Set by on_init().
  std::vector<sf::Vector2f> m_watchman_spawn_positions;

  //! @brief Watchman navmesh: the building floor minus the authored rooms, so Watchmen never enter them. Set by on_init().
  PathFinding::SpatialHashGridSharedPtr m_watchman_navmesh;

  //! @brief The building's structure and wall entities by cell, filled by Sys::ProcGen::UniversityBuildingGenerator and
  //! read through Utils::University. Set by on_init().
  PathFinding::SpatialHashGridSharedPtr m_building_sm;

  //! @brief Shared sound bank used to play/stop university-related audio
  Audio::SoundBank &m_sound_bank;

  //! @brief Store of game systems the scene drives each update
  Sys::Store &m_sys;
};

} // namespace Game::Scene

#endif // SRC_SCENECONTROL_SCENES_UNIVERSITYSCENE_HPP__
