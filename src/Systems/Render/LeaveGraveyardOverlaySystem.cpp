#include <Audio/SoundBank.hpp>
#include <Components/SceneSettings/Paused.hpp>
#include <Events/LeaveLevelEvent.hpp>
#include <Events/OverlayEvent.hpp>
#include <Systems/Render/LeaveGraveyardOverlaySystem.hpp>

namespace Game::Sys
{

LeaveGraveyardOverlaySystem::LeaveGraveyardOverlaySystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseOverlaySystem( reg, window, sound_bank )
{
  std::ignore = get_systems_event_queue().sink<Events::OverlayEvent>().connect<&LeaveGraveyardOverlaySystem::on_overlay_event>( this );
}

bool LeaveGraveyardOverlaySystem::is_open() { return get_pause_reason( reg() ) == Cmp::SceneSettings::Paused::Reason::LEAVE_PROMPT; }

void LeaveGraveyardOverlaySystem::open()
{
  if ( get_pause_reason( reg() ) != Cmp::SceneSettings::Paused::Reason::NONE ) { return; }
  set_pause_reason( Cmp::SceneSettings::Paused::Reason::LEAVE_PROMPT );
  m_selected = kNoRow;
  // like a tooltip pause: one-shot effects (the horse's neigh) play out, but looping ones must not play on
  cancel_bow_draw();
  m_sound_bank.suspend_effect_loops();
  SPDLOG_DEBUG( "Leave graveyard prompt opened" );
}

void LeaveGraveyardOverlaySystem::close()
{
  if ( not is_open() ) { return; }
  set_pause_reason( Cmp::SceneSettings::Paused::Reason::NONE );
  m_sound_bank.resume_effect_loops();
  SPDLOG_DEBUG( "Leave graveyard prompt closed" );
}

void LeaveGraveyardOverlaySystem::update( [[maybe_unused]] sf::Time dt )
{
  if ( not is_open() ) { return; }
  render_selection_menu( "Do you want to leave the grave yard?", "", true, kRows, m_selected, "Up/Down to choose, E to confirm (Y / N)" );
}

void LeaveGraveyardOverlaySystem::on_overlay_event( const Events::OverlayEvent &ev )
{
  using Action = Events::OverlayEvent::OverlayActions;
  if ( not is_open() ) { return; }

  bool leave = false;
  switch ( ev.action )
  {
    case Action::LEAVE_PREV:
    case Action::LEAVE_NEXT:
      m_selected = step_selection( m_selected, kRows.size(), ev.action == Action::LEAVE_NEXT );
      return;
    case Action::LEAVE_CONFIRM:
      leave = m_selected == kYesRow;
      break;
    case Action::LEAVE_YES:
      leave = true;
      break;
    case Action::LEAVE_NO:
      break;
    default:
      return;
  }

  close();
  if ( leave ) { get_systems_event_queue().trigger( Events::LeaveLevelEvent{} ); }
}

} // namespace Game::Sys
