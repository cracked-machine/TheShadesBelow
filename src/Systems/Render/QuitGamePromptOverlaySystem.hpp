#ifndef SRC_SYSTEMS_RENDER_QUITGAMEPROMPTOVERLAYSYSTEM_HPP__
#define SRC_SYSTEMS_RENDER_QUITGAMEPROMPTOVERLAYSYSTEM_HPP__

#include <Systems/Render/YesNoModalOverlaySystem.hpp>

namespace Game::Sys
{

//! @brief The "Quit to the title screen?" Yes/No prompt, opened by pressing Escape in the scenes that sit directly above
//! the title (see OverlayArbitrationSystem::has_quit_prompt()). Gameplay is paused while the scene's
//! Cmp::SceneSettings::Paused reason is QUIT_GAME_PROMPT. OverlayArbitrationSystem opens it on Events::OverlayEvent
//! QUIT_GAME_PROMPT_OPEN. Yes stops all sound and requests Events::SceneManagerEvent QUIT_GAME, losing the run.
class QuitGamePromptOverlaySystem : public YesNoModalOverlaySystem
{
public:
  //! @brief Construct a new Quit Game Prompt Overlay System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  //! @param scenemanager_event_dispatcher Dispatcher used to request the return to the title scene
  QuitGamePromptOverlaySystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank,
                               entt::dispatcher &scenemanager_event_dispatcher );

protected:
  //! @brief Quit to the title: stops all sound and enqueues Events::SceneManagerEvent QUIT_GAME.
  void on_yes() override;

private:
  //! @brief Dispatcher used to request the return to the title scene.
  entt::dispatcher &m_scenemanager_event_dispatcher;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_RENDER_QUITGAMEPROMPTOVERLAYSYSTEM_HPP__
