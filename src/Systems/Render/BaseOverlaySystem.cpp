#include <Audio/SoundBank.hpp>
#include <Events/PlayerActionEvent.hpp>
#include <Systems/Render/BaseOverlaySystem.hpp>

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <Systems/Stores/FontStore.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Constants.hpp>

#include <imgui-SFML.h>
#include <imgui.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <stdexcept>
#include <string>
#include <tuple>

namespace Game::Sys
{

namespace
{
//! @brief Window flags for the overlays' display-only ImGui windows: they never take the mouse from the game or come in
//! front of other overlays.
constexpr ImGuiWindowFlags kOverlayWindowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings |
                                                 ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus |
                                                 ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoScrollbar;
} // namespace

BaseOverlaySystem::BaseOverlaySystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : RenderSystem( reg, window, sound_bank )
{
}

BaseOverlaySystem::TextAlign BaseOverlaySystem::to_text_align( std::string_view align )
{
  if ( align == "center" ) return TextAlign::CENTER;
  if ( align == "right" ) return TextAlign::RIGHT;
  return TextAlign::LEFT;
}

void BaseOverlaySystem::begin_overlay_window( const char *id )
{
  ImGui::SetNextWindowPos( ImVec2( 0.f, 0.f ) );
  ImGui::SetNextWindowSize( ImGui::GetIO().DisplaySize );
  ImGui::PushStyleVar( ImGuiStyleVar_WindowPadding, ImVec2( 0.f, 0.f ) );
  ImGui::PushStyleVar( ImGuiStyleVar_FrameRounding, 0.f );
  ImGui::PushFont( FontStore::get_imgui_font( "font.default", Cmp::FontStyle::REGULAR, FontStore::kImGuiDefaultPx ) );
  // the return value only says whether the window is collapsed or clipped; an invisible full-screen window never is
  std::ignore = ImGui::Begin( id, nullptr, kOverlayWindowFlags );
}

void BaseOverlaySystem::end_overlay_window()
{
  ImGui::End();
  ImGui::PopFont();
  ImGui::PopStyleVar( 2 );
}

sf::Vector2f BaseOverlaySystem::measure_text( std::string_view text, float size )
{
  const ImVec2 measured = FontStore::get_imgui_font( "font.default", Cmp::FontStyle::REGULAR, size )
                              ->CalcTextSizeA( size, FLT_MAX, 0.f, text.data(), text.data() + text.size() );
  return { measured.x, measured.y };
}

void BaseOverlaySystem::draw_text(
    std::string_view text, float size, sf::Vector2f pos, sf::Color fill, TextAlign align, sf::Color outline, float outline_thickness
)
{
  if ( text.empty() ) return;
  ImFont *font = FontStore::get_imgui_font( "font.default", Cmp::FontStyle::REGULAR, size );
  if ( align == TextAlign::CENTER ) { pos.x -= measure_text( text, size ).x / 2.f; }
  else if ( align == TextAlign::RIGHT ) { pos.x -= measure_text( text, size ).x; }

  auto &draw_list = *ImGui::GetWindowDrawList();
  const char *begin = text.data();
  const char *end = text.data() + text.size();
  // the outline: the text in the outline colour at the eight offsets round it, then the text itself on top
  if ( outline_thickness > 0.f and outline.a > 0 )
  {
    constexpr std::array<std::pair<float, float>, 8> kOffsets{
        { { -1.f, -1.f }, { 0.f, -1.f }, { 1.f, -1.f }, { -1.f, 0.f }, { 1.f, 0.f }, { -1.f, 1.f }, { 0.f, 1.f }, { 1.f, 1.f } }
    };
    for ( const auto &[dx, dy] : kOffsets )
    {
      draw_list
          .AddText( font, size, ImVec2( pos.x + ( dx * outline_thickness ), pos.y + ( dy * outline_thickness ) ), to_imu32( outline ), begin, end );
    }
  }
  draw_list.AddText( font, size, pos, to_imu32( fill ), begin, end );
}

void BaseOverlaySystem::render_outlines( const Render::UiLayout &ui_layout )
{
  for ( const auto &outline : ui_layout.m_outlines )
  {
    render_outline( outline );
  }
}

void BaseOverlaySystem::render_outline( const Render::UiLayout::Outline &outline )
{
  sf::RectangleShape rect;
  rect.setSize( outline.rect.size );
  rect.setPosition( outline.rect.position );
  rect.setFillColor( outline.fill_color );
  rect.setOutlineColor( outline.line_color );
  rect.setOutlineThickness( static_cast<float>( outline.line_thickness ) );
  rect.setRotation( outline.rotation );
  draw_screen( rect );
}

bool BaseOverlaySystem::begin_layout_window( const Render::UiLayout &ui_layout, const char *id, int extra_flags )
{
  const auto main_outline_it = std::ranges::find( ui_layout.m_outlines, std::string( "main_outline" ), &Render::UiLayout::Outline::name );
  if ( main_outline_it != ui_layout.m_outlines.end() )
  {
    ImGui::SetNextWindowPos( ImVec2( main_outline_it->rect.position.x, main_outline_it->rect.position.y ) );
    ImGui::SetNextWindowSize( ImVec2( main_outline_it->rect.size.x, main_outline_it->rect.size.y ) );
  }
  else
  {
    ImGui::SetNextWindowPos( ImVec2( 0.f, 0.f ) );
    ImGui::SetNextWindowSize( ImGui::GetIO().DisplaySize );
  }
  constexpr ImGuiWindowFlags kWindowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings |
                                            ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoMove;
  return ImGui::Begin( id, nullptr, kWindowFlags | extra_flags );
}

void BaseOverlaySystem::render_outlines_imgui( const Render::UiLayout &ui_layout )
{
  ImDrawList *draw_list = ImGui::GetWindowDrawList();
  // the layout places outlines anywhere on screen, not just inside this window
  draw_list->PushClipRectFullScreen();
  for ( const auto &outline : ui_layout.m_outlines )
  {
    // the corners of the rectangle grown by `grow` on each side, turned about its top-left corner like sf::RectangleShape
    const float cos_a = std::cos( outline.rotation.asRadians() );
    const float sin_a = std::sin( outline.rotation.asRadians() );
    auto corners = [&]( float grow )
    {
      const sf::Vector2f size = outline.rect.size;
      const std::array<sf::Vector2f, 4> local{
          sf::Vector2f( -grow, -grow ),
          sf::Vector2f( size.x + grow, -grow ),
          sf::Vector2f( size.x + grow, size.y + grow ),
          sf::Vector2f( -grow, size.y + grow )
      };
      std::array<ImVec2, 4> screen{};
      for ( std::size_t i = 0; i < local.size(); ++i )
      {
        const sf::Vector2f &p = local.at( i );
        screen.at( i
        ) = ImVec2( outline.rect.position.x + ( p.x * cos_a ) - ( p.y * sin_a ), outline.rect.position.y + ( p.x * sin_a ) + ( p.y * cos_a ) );
      }
      return screen;
    };

    const auto fill = corners( 0.f );
    draw_list->AddQuadFilled( fill.at( 0 ), fill.at( 1 ), fill.at( 2 ), fill.at( 3 ), to_imu32( outline.fill_color ) );
    if ( outline.line_thickness != 0 )
    {
      // ImGui centres a line on its path; SFML draws a positive thickness outside the rectangle, a negative one inside
      const auto thickness = static_cast<float>( outline.line_thickness );
      const auto line = corners( thickness / 2.f );
      draw_list->AddQuad( line.at( 0 ), line.at( 1 ), line.at( 2 ), line.at( 3 ), to_imu32( outline.line_color ), std::abs( thickness ) );
    }
  }
  draw_list->PopClipRect();
}

void BaseOverlaySystem::render_icon( const Sys::SpriteKey &sprite_key, std::size_t sprite_index, sf::Vector2f screen_pos, float scale,
                                     sf::Color tint )
{

  if ( sprite_key.empty() ) return;
  const Sprites::SpriteSheet &sheet = Sys::SpriteStore::instance().get( sprite_key );

  // each frame is one rectangle of the sheet's texture: vertex 0 is its top-left, vertex 5 its bottom-right
  const sf::VertexArray &frame = sheet.get_vertex_array( sprite_index );
  const sf::Vector2i tex_top_left( frame[0].texCoords );
  const sf::Vector2i tex_bottom_right( frame[5].texCoords );
  const sf::Sprite sprite( sheet.texture(), sf::IntRect( tex_top_left, tex_bottom_right - tex_top_left ) );

  ImGui::SetCursorScreenPos( screen_pos );
  ImGui::Image( sprite, sheet.sprite_size() * scale, tint );
}

unsigned int BaseOverlaySystem::scaled_char_size( unsigned int design_size, const Render::UiLayout *ui_layout )
{
  return std::max( 1u, static_cast<unsigned int>( std::lround( static_cast<float>( design_size ) * ui_scale( ui_layout ) ) ) );
}

void BaseOverlaySystem::render_selection_menu(
    std::string_view title, std::string_view subtitle, bool subtitle_ok, std::span<const std::string_view> rows, std::size_t selected,
    std::string_view hint
)
{
  constexpr float kMenuTopFraction = 0.2f;
  constexpr float kMenuFontPx = 40.f;
  constexpr float kLabelColumnWidth = 220.f;
  constexpr float kMarkerColumnWidth = 40.f;
  const ImVec4 kTitleColour( 1.f, 0.85f, 0.4f, 1.f );
  const ImVec4 kWarningColour( 1.f, 0.3f, 0.3f, 1.f );
  const ImVec4 kHintColour( 0.75f, 0.75f, 0.75f, 1.f );

  const ImVec2 display_size = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos( ImVec2( display_size.x * 0.5f, display_size.y * kMenuTopFraction ), ImGuiCond_Always, ImVec2( 0.5f, 0.f ) );
  ImGui::SetNextWindowBgAlpha( 0.75f );
  // display-only: the caller drives the selection, so it never takes the mouse from the game
  constexpr ImGuiWindowFlags kWindowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings |
                                            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing |
                                            ImGuiWindowFlags_NoNav;
  ImGui::PushFont( FontStore::get_imgui_font( "font.default", Cmp::FontStyle::REGULAR, kMenuFontPx ) );
  if ( ImGui::Begin( "##selection_menu", nullptr, kWindowFlags ) )
  {
    ImGui::TextColored( kTitleColour, "%s", std::string( title ).c_str() );
    ImGui::TextColored( subtitle_ok ? kHintColour : kWarningColour, "%s", std::string( subtitle ).c_str() );
    ImGui::Separator();

    if ( ImGui::BeginTable( "##selection_menu_table", 2, ImGuiTableFlags_SizingFixedFit ) )
    {
      ImGui::TableSetupColumn( "label", ImGuiTableColumnFlags_WidthFixed, kLabelColumnWidth );
      ImGui::TableSetupColumn( "marker", ImGuiTableColumnFlags_WidthFixed, kMarkerColumnWidth );
      for ( std::size_t row = 0; row < rows.size(); ++row )
      {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex( 0 );
        ImGui::TextUnformatted( rows[row].data(), rows[row].data() + rows[row].size() );
        ImGui::TableSetColumnIndex( 1 );
        if ( row == selected ) { ImGui::TextUnformatted( "<" ); }
      }
      ImGui::EndTable();
    }

    ImGui::Separator();
    ImGui::TextColored( kHintColour, "%s", std::string( hint ).c_str() );
  }
  ImGui::End();
  ImGui::PopFont();
}

std::size_t BaseOverlaySystem::step_selection( std::size_t selected, std::size_t row_count, bool next )
{
  if ( next ) return selected + 1 < row_count ? selected + 1 : selected;
  return selected > 0 ? selected - 1 : selected;
}

Cmp::SceneSettings::Paused::Reason BaseOverlaySystem::get_pause_reason( entt::registry &reg )
{
  auto paused_view = reg.view<Cmp::SceneSettings::Paused>();
  if ( paused_view.empty() ) { return Cmp::SceneSettings::Paused::Reason::NONE; }
  return paused_view.get<Cmp::SceneSettings::Paused>( paused_view.front() ).reason;
}

void BaseOverlaySystem::set_pause_reason( Cmp::SceneSettings::Paused::Reason reason )
{
  auto paused_view = reg().view<Cmp::SceneSettings::Paused>();
  if ( paused_view.empty() ) { return; }
  paused_view.get<Cmp::SceneSettings::Paused>( paused_view.front() ).reason = reason;
}

void BaseOverlaySystem::cancel_bow_draw()
{
  get_systems_event_queue().trigger( Events::PlayerActionEvent( Events::PlayerActionEvent::GameActions::CANCEL_BOW ) );
}

void BaseOverlaySystem::on_modal_open()
{
  // cancel before pausing the effects so the draw sfx is stopped, not paused and later resumed
  cancel_bow_draw();
  m_sound_bank.pause_effects();
}

void BaseOverlaySystem::on_modal_close()
{
  m_sound_bank.resume_effects();
}

} // namespace Game::Sys
