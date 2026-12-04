#ifndef SRC_SYSTEMS_RENDER_COMPLETEGRAVEYARDPROMPTOVERLAYSYSTEM_HPP__
#define SRC_SYSTEMS_RENDER_COMPLETEGRAVEYARDPROMPTOVERLAYSYSTEM_HPP__

#include <Systems/Render/YesNoModalOverlaySystem.hpp>

namespace Game::Sys
{

//! @brief The "Do you want to leave the grave yard?" Yes/No prompt, opened by activating the cart horse (see
//! CartHorseSystem). Gameplay is paused while the scene's Cmp::SceneSettings::Paused reason is COMPLETE_GRAVEYARD_PROMPT.
//! OverlayArbitrationSystem opens it on Events::OverlayEvent COMPLETE_GRAVEYARD_PROMPT_OPEN. Yes completes the level
//! (sends Events::LeaveLevelEvent, handled by CartHorseSystem).
class CompleteGraveyardPromptOverlaySystem : public YesNoModalOverlaySystem
{
public:
  //! @brief Construct a new Complete Graveyard Prompt Overlay System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  CompleteGraveyardPromptOverlaySystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

protected:
  //! @brief Leave the level: sends Events::LeaveLevelEvent.
  void on_yes() override;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_RENDER_COMPLETEGRAVEYARDPROMPTOVERLAYSYSTEM_HPP__
