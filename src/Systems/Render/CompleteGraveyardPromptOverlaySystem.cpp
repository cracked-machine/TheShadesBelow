#include <Events/LeaveLevelEvent.hpp>
#include <Systems/Render/CompleteGraveyardPromptOverlaySystem.hpp>

namespace Game::Sys
{

CompleteGraveyardPromptOverlaySystem::CompleteGraveyardPromptOverlaySystem( entt::registry &reg, sf::RenderWindow &window,
                                                                            Audio::SoundBank &sound_bank )
    : YesNoModalOverlaySystem( reg, window, sound_bank, Cmp::SceneSettings::Paused::Reason::COMPLETE_GRAVEYARD_PROMPT,
                               "Do you want to leave the grave yard?", "", true )
{
}

void CompleteGraveyardPromptOverlaySystem::on_yes() { get_systems_event_queue().trigger( Events::LeaveLevelEvent{} ); }

} // namespace Game::Sys
