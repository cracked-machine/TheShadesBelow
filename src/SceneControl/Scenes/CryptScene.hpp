#ifndef SRC_SCENECONTROL_SCENES_CRYPTSCENE_HPP__
#define SRC_SCENECONTROL_SCENES_CRYPTSCENE_HPP__

#include <SceneControl/Events/ProcessCryptSceneInputEvent.hpp>
#include <SceneControl/Scene.hpp>


#include <SFML/System/Clock.hpp>
#include <SFML/System/Vector2.hpp>

#include <memory>

// clang-format off
namespace Game::Sys { class Store; }
namespace Game::Audio { class SoundBank; }
namespace Game::Sys::Crypt { class CryptVariant; }
// clang-format on

namespace Game::Scene
{

//! @brief The crypt dungeon scene: a procedurally generated set of rooms the player explores,
//! fighting NPCs and triggering shockwave/priest weapon effects, until they reach the end room.
class CryptScene : public Scene<Events::ProcessCryptSceneInputEvent>
{
public:
  //! @brief Construct a new CryptScene object
  //! @param sound_bank Shared sound bank used to play/stop crypt-related audio
  //! @param system_store Store of game systems the scene drives each update
  //! @param nav_event_dispatcher Used to notify the SceneInputRouter when new input events are available
  CryptScene( Audio::SoundBank &sound_bank, Sys::Store &system_store, entt::dispatcher &nav_event_dispatcher );

  //! @brief Destroy the CryptScene object. Defined out of line (like the constructor) so Sys::Crypt::CryptVariant can stay forward declared.
  ~CryptScene() override;

  //! @brief Picks the crypt variant, builds the crypt level (rooms, navmeshes, floor tiles, torch flame particles) and
  //! initializes persistent state
  void on_init() override;

  //! @brief Restores player position and lets the variant set up the rooms on first entry, and locks player movement until
  //! the scene has loaded
  void on_enter() override;

  //! @brief Destroys the crypt shuffle timer, stops footstep audio, removes the player's extra life, and delays for a forced loading screen
  void on_exit() override;

  //! @brief Get the name of the scene
  //! @return std::string "CryptScene"
  std::string get_name() const override { return "CryptScene"; }

  //! @brief Get the registry object owned by the scene
  //! @return entt::registry&
  entt::registry &registry() override;

protected:
  //! @brief Advances all crypt-related systems (animation, NPCs, footsteps, loot, shockwaves, player, passages,
  //! particles) for one frame and renders the game
  //! @param dt The time elapsed since the last update
  void do_update( [[maybe_unused]] sf::Time dt ) override;

private:
  //! @brief Re-wires the freshly (re)created navmeshes into the systems that depend on them, and switches the shared
  //! hazard field systems to the crypt rules
  void reinit_navmesh();

  //! @brief Seed the variant's spreading hazard (see Sys::Crypt::CryptVariant::spreading_hazard()) on open floor near
  //! the map centre. Does nothing for variants without one.
  void seed_hazard_field();

  //! @brief Spread the variant's hazard field and check for collisions with it; removes the floor under new sinkhole cells.
  //! @param dt The time elapsed since the last update
  void update_hazard_field( sf::Time dt );

  //! @brief Remove the floor mesh tile at a position, e.g. under a sinkhole cell
  //! @param pos Pixel position of the cell
  void remove_floor_tile( sf::Vector2f pos );

  //! @brief Shared sound bank used to play/stop crypt-related audio
  Audio::SoundBank &m_sound_bank;

  //! @brief Store of game systems the scene drives each update
  Sys::Store &m_sys;

  //! @brief The crypt design picked by Sys::Crypt::CryptVariantArbiter for this scene
  std::unique_ptr<Sys::Crypt::CryptVariant> m_variant;
};

} // namespace Game::Scene

#endif // SRC_SCENECONTROL_SCENES_CRYPTSCENE_HPP__
