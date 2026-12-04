#ifndef SRC_SYSTEMS_RENDER_YESNOMODALOVERLAYSYSTEM_HPP__
#define SRC_SYSTEMS_RENDER_YESNOMODALOVERLAYSYSTEM_HPP__

#include <Components/SceneSettings/Paused.hpp>
#include <Systems/Render/BaseOverlaySystem.hpp>

#include <SFML/System/Time.hpp>

#include <array>
#include <cstddef>
#include <string_view>

// clang-format off
namespace Game::Events { struct OverlayEvent; }
// clang-format on

namespace Game::Sys
{

//! @brief Base for the modal "Yes/No" prompts. While open, gameplay is paused with the derived prompt's
//! Cmp::SceneSettings::Paused reason. OverlayArbitrationSystem opens it; this class handles the generic
//! Events::OverlayEvent PROMPT_PREV/PROMPT_NEXT/PROMPT_CONFIRM/PROMPT_YES/PROMPT_NO actions (only one modal can be open
//! at a time, so only the open prompt reacts). No closes the prompt; Yes closes it and calls on_yes().
class YesNoModalOverlaySystem : public BaseOverlaySystem
{
public:
  //! @brief True while the prompt is open (the scene's pause reason is this prompt's reason).
  [[nodiscard]] bool is_open();

  //! @brief Open the prompt with "No" selected: cancels any bow draw and suspends looping sound effects. No-op if the
  //! scene is already paused for any reason.
  void open();

  //! @brief Close the prompt and resume looping sound effects. No-op if it is not open.
  void close();

  //! @brief Draw the prompt, if open.
  //! @param dt
  void update( sf::Time dt ) override;

protected:
  //! @brief Construct a new Yes/No prompt
  //! @param reg
  //! @param window
  //! @param sound_bank
  //! @param reason the pause reason held while this prompt is open
  //! @param title the question
  //! @param subtitle the line under the question, may be empty
  //! @param subtitle_ok false to show the sub-title in red, e.g. a warning
  YesNoModalOverlaySystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank,
                           Cmp::SceneSettings::Paused::Reason reason, std::string_view title, std::string_view subtitle,
                           bool subtitle_ok );

  //! @brief Called after the prompt closes with "Yes".
  virtual void on_yes() = 0;

private:
  //! @brief Handle the prompt's own overlay actions while it is open.
  //! @param ev
  void on_overlay_event( const Events::OverlayEvent &ev );

  //! @brief The prompt rows, in display order.
  static constexpr std::array<std::string_view, 2> kRows{ "Yes", "No" };
  //! @brief Index of "Yes" in kRows.
  static constexpr std::size_t kYesRow{ 0 };
  //! @brief Index of "No" in kRows: the default selection, so a stray confirm never answers Yes.
  static constexpr std::size_t kNoRow{ 1 };

  //! @brief The pause reason held while this prompt is open.
  Cmp::SceneSettings::Paused::Reason m_reason;
  //! @brief The question.
  std::string_view m_title;
  //! @brief The line under the question.
  std::string_view m_subtitle;
  //! @brief false to show the sub-title in red.
  bool m_subtitle_ok;
  //! @brief The selected row of kRows.
  std::size_t m_selected{ kNoRow };
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_RENDER_YESNOMODALOVERLAYSYSTEM_HPP__
