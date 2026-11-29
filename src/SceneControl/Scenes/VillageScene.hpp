#ifndef SRC_SCENECONTROL_SCENES_VILLAGESCENE_HPP__
#define SRC_SCENECONTROL_SCENES_VILLAGESCENE_HPP__

#include <SceneControl/Events/ProcessVillageSceneInputEvent.hpp>
#include <SceneControl/Scene.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/System/Time.hpp>

// clang-format off
namespace Game::Sys { class Store; }
namespace Game::Audio { class SoundBank; }
// clang-format on

namespace Game::Scene
{

//! @brief The village scene: the final level of the game (level depth == Cmp::Persist::MaxLevelDepth).
//! Built from the hand-authored res/scenes/village.json layout, plus procedurally placed building outlines
//! (see Sys::ProcGen::VillageBuildingGenerator) linked by pathways (see Sys::ProcGen::VillagePathwayGenerator).
class VillageScene : public Scene<Events::ProcessVillageSceneInputEvent>
{
public:
  //! @brief Construct a new VillageScene object
  //! @param sound_bank Shared sound bank used to play/stop village-related audio
  //! @param system_store Store of game systems the scene drives each update
  //! @param nav_event_dispatcher Used to notify the SceneInputRouter when new input events are available
  VillageScene( Audio::SoundBank &sound_bank, Sys::Store &system_store, entt::dispatcher &nav_event_dispatcher )
      : Scene( nav_event_dispatcher ),
        m_sound_bank( sound_bank ),
        m_sys( system_store )
  {
  }

  //! @brief Builds the village from its scene data (walls, paths, floor tiles), generates its buildings, builds the navmeshes, advances the level
  //! depth and initializes persistent state
  void on_init() override;

  //! @brief Places the player at the start position on first spawn and starts the village music
  void on_enter() override;

  //! @brief Clears the registry, stops music/footstep audio, and clears floor tiles
  void on_exit() override;

  //! @brief Get the name of the scene
  //! @return std::string "VillageScene"
  [[nodiscard]] std::string get_name() const override { return "VillageScene"; }

  //! @brief Get the registry object owned by the scene
  //! @return entt::registry&
  entt::registry &registry() override;

protected:
  //! @brief Advances the player-related systems for one frame, renders the game and the HUD overlays
  //! @param dt The time elapsed since the last update
  void do_update( sf::Time dt ) override;

private:
  //! @brief Shared sound bank used to play/stop village-related audio
  Audio::SoundBank &m_sound_bank;

  //! @brief Store of game systems the scene drives each update
  Sys::Store &m_sys;

  //! @brief Watchman navmesh: only the village path cells and building floors, see
  //!        Factory::Pathfinding::create_village_watchman_navmesh().
  PathFinding::SpatialHashGridSharedPtr m_watchman_navmesh;

  //! @brief Re-wires the scene's navmeshes into the systems that depend on them
  void reinit_system_spatial_maps();
};

} // namespace Game::Scene

#endif // SRC_SCENECONTROL_SCENES_VILLAGESCENE_HPP__
