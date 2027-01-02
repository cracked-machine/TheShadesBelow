#include <Components/SceneSettings/Paused.hpp>
#include <Systems/Render/WeaponModOverlaySystem.hpp>
#include <Systems/Stores/FontStore.hpp>

#include <SFML/Graphics/Color.hpp>

#include <imgui.h>

namespace Game::Sys
{

WeaponModOverlaySystem::WeaponModOverlaySystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseOverlaySystem( reg, window, sound_bank ),
      m_ui_layout( std::make_unique<Render::UiLayout>( "res/ui/weaponmod.json" ) )
{
}

bool WeaponModOverlaySystem::is_open() { return get_pause_reason( reg() ) == Cmp::SceneSettings::Paused::Reason::WEAPON_MOD; }

void WeaponModOverlaySystem::open()
{
  // refused while paused for any reason, e.g. a pausing tooltip: it never opens on top of another modal overlay
  if ( get_pause_reason( reg() ) != Cmp::SceneSettings::Paused::Reason::NONE ) { return; }
  set_pause_reason( Cmp::SceneSettings::Paused::Reason::WEAPON_MOD );
  on_modal_open();
}

void WeaponModOverlaySystem::close()
{
  if ( not is_open() ) { return; }
  set_pause_reason( Cmp::SceneSettings::Paused::Reason::NONE );
  on_modal_close();
}

void WeaponModOverlaySystem::update( [[maybe_unused]] sf::Time dt )
{
  if ( not is_open() ) { return; }

  // the layout is authored at its Tiled map size; rescale it if the window resolution has changed (no-op otherwise)
  m_ui_layout->sync_to( m_window.getSize() );

  // all ImGui, so the overlay draws in front of other ImGui overlays (e.g. the HUD's meters). SFML would draw under them
  ImGui::PushFont( Sys::FontStore::get_imgui_font( "font.default", Cmp::FontStyle::REGULAR, Sys::FontStore::kImGuiDefaultPx ) );
  if ( begin_layout_window( *m_ui_layout, "##weapon_mod", ImGuiWindowFlags_None ) )
  {
    render_outlines_imgui( *m_ui_layout );
    for ( const auto &icon : m_ui_layout->m_icons )
    {
      render_icon( icon.type, static_cast<std::size_t>( icon.index ), icon.rect.position, icon.scale );
    }
    // Tiled point y is the text baseline; the text's top is about a font size above it
    for ( const auto &text : m_ui_layout->m_texts )
    {
      const auto font_size = static_cast<float>( text.font_size );
      draw_text( text.value, font_size, text.rect.position - sf::Vector2f{ 0.f, font_size }, sf::Color::Black );
    }
  }
  ImGui::End();
  ImGui::PopFont();
}

} // namespace Game::Sys
