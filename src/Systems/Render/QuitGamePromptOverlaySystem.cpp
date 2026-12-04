#include <Audio/SoundBank.hpp>
#include <SceneControl/Events/SceneManagerEvent.hpp>
#include <Systems/Render/QuitGamePromptOverlaySystem.hpp>

namespace Game::Sys
{

QuitGamePromptOverlaySystem::QuitGamePromptOverlaySystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank,
                                                          entt::dispatcher &scenemanager_event_dispatcher )
    : YesNoModalOverlaySystem( reg, window, sound_bank, Cmp::SceneSettings::Paused::Reason::QUIT_GAME_PROMPT, "Quit to the title screen?",
                               "All progress in this game will be lost", false ),
      m_scenemanager_event_dispatcher( scenemanager_event_dispatcher )
{
}

void QuitGamePromptOverlaySystem::on_yes()
{
  m_sound_bank.stop_all();
  m_scenemanager_event_dispatcher.enqueue( Events::SceneManagerEvent( Events::SceneManagerEvent::Type::QUIT_GAME ) );
}

} // namespace Game::Sys
