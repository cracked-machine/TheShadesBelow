#include <Audio/SoundBank.hpp>
#include <Events/OverlayEvent.hpp>
#include <Systems/Render/YesNoModalOverlaySystem.hpp>

#include <spdlog/spdlog.h>

namespace Game::Sys
{

YesNoModalOverlaySystem::YesNoModalOverlaySystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank,
                                                  Cmp::SceneSettings::Paused::Reason reason, std::string_view title,
                                                  std::string_view subtitle, bool subtitle_ok )
    : BaseOverlaySystem( reg, window, sound_bank ),
      m_reason( reason ),
      m_title( title ),
      m_subtitle( subtitle ),
      m_subtitle_ok( subtitle_ok )
{
  std::ignore = get_systems_event_queue().sink<Events::OverlayEvent>().connect<&YesNoModalOverlaySystem::on_overlay_event>( this );
}

bool YesNoModalOverlaySystem::is_open() { return get_pause_reason( reg() ) == m_reason; }

void YesNoModalOverlaySystem::open()
{
  if ( get_pause_reason( reg() ) != Cmp::SceneSettings::Paused::Reason::NONE ) { return; }
  set_pause_reason( m_reason );
  m_selected = kNoRow;
  // like a tooltip pause: one-shot effects (e.g. the horse's neigh) play out, but looping ones must not play on
  cancel_bow_draw();
  m_sound_bank.suspend_effect_loops();
  SPDLOG_DEBUG( "Prompt opened: {}", m_title );
}

void YesNoModalOverlaySystem::close()
{
  if ( not is_open() ) { return; }
  set_pause_reason( Cmp::SceneSettings::Paused::Reason::NONE );
  m_sound_bank.resume_effect_loops();
  SPDLOG_DEBUG( "Prompt closed: {}", m_title );
}

void YesNoModalOverlaySystem::update( [[maybe_unused]] sf::Time dt )
{
  if ( not is_open() ) { return; }
  render_selection_menu( m_title, m_subtitle, m_subtitle_ok, kRows, m_selected, "Up/Down to choose, E to confirm (Y / N)" );
}

void YesNoModalOverlaySystem::on_overlay_event( const Events::OverlayEvent &ev )
{
  using Action = Events::OverlayEvent::OverlayActions;
  if ( not is_open() ) { return; }

  bool yes = false;
  switch ( ev.action )
  {
    case Action::PROMPT_PREV:
    case Action::PROMPT_NEXT:
      m_selected = step_selection( m_selected, kRows.size(), ev.action == Action::PROMPT_NEXT );
      return;
    case Action::PROMPT_CONFIRM:
      yes = m_selected == kYesRow;
      break;
    case Action::PROMPT_YES:
      yes = true;
      break;
    case Action::PROMPT_NO:
      break;
    default:
      return;
  }

  close();
  if ( yes ) { on_yes(); }
}

} // namespace Game::Sys
