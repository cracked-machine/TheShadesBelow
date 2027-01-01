#include <Components/Persistent/DisplayResolution.hpp>
#include <Components/Persistent/IBasePersistent.hpp>
#include <Components/Shader/SpriteOwner.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderMenuSystem.hpp>
#include <Utils/ImGuiTheme.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <SFML/System/Angle.hpp>
#include <SFML/System/Vector2.hpp>

#include "imgui-SFML.h"
#include <algorithm>
#include <imgui.h>
#include <string>
#include <vector>

namespace Game::Sys
{

RenderMenuSystem::~RenderMenuSystem() = default;

void RenderMenuSystem::render_title()
{
  {
    auto display_size = sf::Vector2f( Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg() ) );

    // shaders
    auto shader_view = reg().view<Cmp::Shader::SpriteOwner>();
    for ( auto [entt, shader] : shader_view.each() )
    {
      if ( not shader.sprite ) continue;
      m_window.draw( *shader.sprite );
    }

    // text
    sf::Color txt_color{ 64, 96, 184 };
    sf::Color txt_outline_color{ 48, 48, 48 };

    render_text(
        "The Shades Below",
        static_cast<int>( display_size.x / 20 ),
        { display_size.x * 0.25f, display_size.y * 0.25f },
        Alignment::CENTER,
        2.f,
        txt_outline_color
    );

    render_text(
        "Press <Enter> key to start",
        static_cast<int>( display_size.x / 40 ),
        { display_size.x * 0.25f, display_size.y * 0.5f },
        Alignment::CENTER,
        3.f,
        txt_color
    );

    render_text(
        "Press <Q> key to quit",
        static_cast<int>( display_size.x / 40 ),
        { display_size.x * 0.25f, ( display_size.y * 0.5f ) + 100.f },
        Alignment::CENTER,
        3.f,
        txt_color
    );

    render_text(
        "Press <S> key for settings",
        static_cast<int>( display_size.x / 40 ),
        { display_size.x * 0.25f, ( display_size.y * 0.5f ) + 200.f },
        Alignment::CENTER,
        3.f,
        txt_color
    );
  }
}

void RenderMenuSystem::render_settings_search_bar()
{
  const float clear_button_width = ImGui::CalcTextSize( "Clear" ).x + ( ImGui::GetStyle().FramePadding.x * 2.f );
  ImGui::SetNextItemWidth( ImGui::GetContentRegionAvail().x - clear_button_width - ImGui::GetStyle().ItemSpacing.x );
  if ( ImGui::InputTextWithHint( "##settings_search", "Search settings...", m_settings_filter.InputBuf, IM_ARRAYSIZE( m_settings_filter.InputBuf ) ) )
  {
    m_settings_filter.Build();
  }
  ImGui::SameLine();
  if ( ImGui::Button( "Clear" ) ) { m_settings_filter.Clear(); }
}

bool RenderMenuSystem::settings_filter_matches( std::string_view text ) const
{
  if ( not m_settings_filter.IsActive() or m_section_matches ) return true;
  return m_settings_filter.PassFilter( text.data(), text.data() + text.size() );
}

void RenderMenuSystem::begin_settings_section( const std::string &title )
{
  m_pending_section = title;
  m_section_matches = m_settings_filter.IsActive() and m_settings_filter.PassFilter( title.c_str() );
}

void RenderMenuSystem::add_section_header()
{
  if ( not m_pending_section.empty() )
  {
    // section titles are bold and larger than the settings text, so the sections stand out. This runs inside the
    // ##settings_list child window, whose font scale multiplies the Settings window's (resolution) scale, so this scale
    // is relative to the bold font's rasterised size.
    constexpr float kSectionTitlePx = 30.f;
    ImGui::PushFont( Utils::imgui_bold_font() );
    ImGui::SetWindowFontScale( kSectionTitlePx / Utils::kImGuiBoldFontPx );
    ImGui::SeparatorText( m_pending_section.c_str() );
    ImGui::SetWindowFontScale( 1.f );
    ImGui::PopFont();
    // vertical gap between the section title and its first setting
    constexpr float kSectionTitlePaddingPx = 10.f;
    ImGui::Dummy( ImVec2( 0.f, kSectionTitlePaddingPx ) );
    m_pending_section.clear();
  }
  m_any_setting_shown = true;
}

void RenderMenuSystem::build_settings_layout( const PersistSystem &persist_sys )
{
  // Settings with no section are left out. Within a section, groups keep the settings' (class name) order: settings sharing
  // a group join the group where its first member appears, and every other setting is a group of one.
  m_settings_layout.clear();
  for ( const auto &setting : persist_sys.get_settings() )
  {
    const std::string &section = setting.get().get_section();
    if ( section.empty() ) continue;

    auto section_it = std::ranges::find( m_settings_layout, section, &SettingsSection::name );
    if ( section_it == m_settings_layout.end() )
    {
      section_it = m_settings_layout.insert(
          m_settings_layout.end(),
          SettingsSection{
              .name = section,
              .groups = {},
          }
      );
    }
    auto &groups = section_it->groups;

    const auto &group = setting.get().get_group();
    auto group_it = group.empty() ? groups.end() : std::ranges::find( groups, group, &SettingsGroup::name );
    if ( group_it != groups.end() ) { group_it->members.push_back( setting ); }
    else
    {
      groups.push_back( SettingsGroup{
          .name = group,
          .members = { setting },
      } );
    }
  }
  std::ranges::stable_sort( m_settings_layout, {}, &SettingsSection::name );
}

void RenderMenuSystem::render_settings( sf::Time dt )
{
  sf::Vector2u display_size = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg() );
  sf::Text title_text( m_font, "Settings", display_size.x / 20 );
  title_text.setFillColor( sf::Color::White );
  title_text.setPosition( { 10.f, 10.f } );
  m_window.draw( title_text );

  sf::Text restore_text( m_font, "Press <U> key to undo changes", display_size.x / 40 );
  restore_text.setFillColor( sf::Color::White );
  auto restore_right_align_px = static_cast<float>( display_size.x ) - restore_text.getGlobalBounds().size.x - 10.f;
  restore_text.setPosition( { restore_right_align_px, 30.f } );
  m_window.draw( restore_text );

  sf::Text exit_text( m_font, "Press <Esc> key to go back", display_size.x / 40 );
  exit_text.setFillColor( sf::Color::White );
  auto exit_right_align_px = static_cast<float>( display_size.x ) - exit_text.getGlobalBounds().size.x - 10.f;
  exit_text.setPosition( { exit_right_align_px, 80.f } );
  m_window.draw( exit_text );

  // ImGUI should be rendered last, on top of the SFML draws above
  render_settings_widgets( dt, title_text.getLocalBounds() );
}

void RenderMenuSystem::render_settings_widgets( sf::Time dt, sf::FloatRect title_text_dimensions )
{

  // need to make sure we call Update() and Render() every frame
  ImGui::SFML::Update( m_window, dt );
  ImGui::Begin( "Settings", nullptr, kImGuiWindowOptions );
  bool settings_list_open = false;
  try
  {
    // keep imgui window in sync with display resolution updates
    auto &display_resolution = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg() );
    const float kFontScaleFactor = 1280.f;

    const auto kPaddingPx = 10.f;
    ImVec2 window_size = ImVec2(
        static_cast<float>( display_resolution.x ) - kPaddingPx,
        static_cast<float>( display_resolution.y ) - ( title_text_dimensions.size.y * 2 ) - kPaddingPx
    );
    ImGui::SetWindowSize( "Settings", window_size );
    ImGui::SetWindowPos( "Settings", ImVec2( kPaddingPx, title_text_dimensions.size.y * 2 ) );
    ImGui::SetWindowFontScale( static_cast<float>( display_resolution.x ) / kFontScaleFactor );

    // search bar stays above the scrolling settings list
    render_settings_search_bar();
    ImGui::BeginChild( "##settings_list" );
    settings_list_open = true;
    m_pending_section.clear();
    m_section_matches = false;
    m_any_setting_shown = false;

    // also match the class name, which the hints may not contain
    const auto filter_matches = [this]( const Cmp::Persist::IBasePersistent &setting )
    {
      return settings_filter_matches( setting.get_longhint() ) or settings_filter_matches( setting.get_inlinehint() ) or
             settings_filter_matches( setting.class_name() );
    };

    constexpr float kSettingsIndentPx = 40.f;
    for ( const auto &section : m_settings_layout )
    {
      begin_settings_section( section.name );
      for ( const SettingsGroup &group : section.groups )
      {
        // a group is shown whole if its name or any member matches
        const auto &members = group.members;
        const bool matches = ( not group.name.empty() and settings_filter_matches( group.name ) ) or
                             std::ranges::any_of( members, [&]( const auto &member ) { return filter_matches( member.get() ); } );
        if ( not matches ) continue;
        add_section_header();

        // every group is indented one level: an ungrouped setting's long hint and widget, or a named group's name. A named
        // group's long hint and widgets are indented one level further, under its name.
        const bool named = not group.name.empty();
        const float indent_px = named ? kSettingsIndentPx * 2.f : kSettingsIndentPx;
        if ( named )
        {
          ImGui::Indent( kSettingsIndentPx );
          ImGui::TextUnformatted( group.name.c_str() );
          ImGui::Unindent( kSettingsIndentPx );
        }
        ImGui::Indent( indent_px );
        // exactly one member of a group has the long hint (checked by scripts/validate_json.py)
        const auto longhint_it = std::ranges::find_if( members, []( const auto &member ) { return not member.get().get_longhint().empty(); } );
        if ( longhint_it != members.end() ) { ImGui::TextWrapped( "%s", longhint_it->get().get_longhint().c_str() ); }
        for ( const auto &member : members )
        {
          ImGui::Indent( kSettingsIndentPx );
          member.get().render_widget();
          ImGui::Unindent( kSettingsIndentPx );
        }
        ImGui::Unindent( indent_px );
      }
    }
  } catch ( const std::exception &e )
  {
    ImGui::TextColored( ImVec4( 1.0f, 0.0f, 0.0f, 1.0f ), "Error rendering settings: %s", e.what() );
  }
  if ( settings_list_open )
  {
    if ( not m_any_setting_shown ) { ImGui::TextDisabled( "No settings match \"%s\"", m_settings_filter.InputBuf ); }
    ImGui::EndChild();
  }
  ImGui::End();
  ImGui::SFML::Render( m_window );

  // Don't recreate the window when the resolution is picked: that happens mid-ImGui-frame (inside Begin/End, before
  // SFML::Render), and recreating it then tears down the GL context that ImGui-SFML's font atlas/device objects are bound to
  // without telling the backend, so the rest of that frame - and every frame after it - renders with stale/dangling GL
  // handles. DisplayResolution::render_widget only records the choice; apply it here, after the frame has been rendered.
  auto &display_resolution = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg() );
  if ( const auto pending_resolution = display_resolution.take_pending() )
  {
    // Only now, after the frame has been fully rendered with the *old* GL context, is it safe
    // to tear the window down. ImGui::SFML::Shutdown/Init rebuild the backend's font atlas and
    // device objects against the new context - skipping this step is what left ImGui-SFML
    // rendering with dangling GL handles (the cause of the settings menu visually corrupting).
    // set x/y rather than assigning a Vector2u, which would reset the component's hint and menu fields
    display_resolution.x = pending_resolution->x;
    display_resolution.y = pending_resolution->y;

    ImGui::SFML::Shutdown( m_window );
    m_window.create( sf::VideoMode( display_resolution ), "Your Game Title", sf::State::Fullscreen );
    m_window.setVerticalSyncEnabled( true );
    if ( not ImGui::SFML::Init( m_window ) ) { SPDLOG_ERROR( "Failed to reinitialize ImGui-SFML after display resolution change" ); }
    // ImGui::SFML::Init creates a brand new ImGuiContext, so the theme applied at startup
    // (Engine.cpp) doesn't carry over - it has to be re-applied here.
    Game::Utils::apply_imgui_theme();
    // the new context's font atlas only has the default font, so the grimoire's font has to be re-added too
    Game::Utils::load_imgui_fonts();

    auto shader_view = reg().view<Cmp::Shader::SpriteOwner>();
    for ( auto [entt, shader] : shader_view.each() )
    {
      if ( not shader.sprite ) continue;
      if ( shader.sprite->get_tag() == "TitleShader" || shader.sprite->get_tag() == "CircularDistortion" )
      {
        shader.sprite->resize_texture( display_resolution );
        SPDLOG_DEBUG( "Selected resolution: {}x{}", display_resolution.x, display_resolution.y );
      }
    }
  }
}

void RenderMenuSystem::render_defeat_screen()
{
  {

    sf::Vector2u display_size = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg() );

    sf::Text title_text( m_font, "You died...again!", 96 );
    title_text.setFillColor( sf::Color::White );
    title_text.setPosition( { static_cast<float>( display_size.x ) / 4.f, 100.f } );
    m_window.draw( title_text );

    sf::Text start_text( m_font, "Press <R> key to continue", 48 );
    start_text.setFillColor( sf::Color::White );
    start_text.setPosition( { static_cast<float>( display_size.x ) / 4.f, 200.f } );
    m_window.draw( start_text );
  }
}

void RenderMenuSystem::render_game_complete_screen()
{
  // the previous scene may have left its world camera view active
  m_window.setView( m_window.getDefaultView() );
  const sf::Vector2u display_size = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg() );

  sf::Text title_text( m_font, "Game Complete!", 96 );
  title_text.setFillColor( sf::Color::White );
  title_text.setPosition( { static_cast<float>( display_size.x ) / 4.f, 100.f } );
  m_window.draw( title_text );

  sf::Text continue_text( m_font, "Press <R> key to return to the title screen", 48 );
  continue_text.setFillColor( sf::Color::White );
  continue_text.setPosition( { static_cast<float>( display_size.x ) / 4.f, 200.f } );
  m_window.draw( continue_text );
}

} // namespace Game::Sys