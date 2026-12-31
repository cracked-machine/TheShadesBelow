#include <Components/Persistent/BasePersistent.hpp>
#include <Components/Persistent/DisplayResolution.hpp>
#include <Components/Shader/SpriteOwner.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderMenuSystem.hpp>
#include <Utils/ImGuiStepSlider.hpp>
#include <Utils/ImGuiTheme.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <SFML/System/Angle.hpp>
#include <SFML/System/Vector2.hpp>

#include "imgui-SFML.h"
#include <algorithm>
#include <format>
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

    render_text( "The Shades Below", static_cast<int>( display_size.x / 20 ), { display_size.x * 0.25f, display_size.y * 0.25f }, Alignment::CENTER,
                 2.f, txt_outline_color );

    render_text( "Press <Enter> key to start", static_cast<int>( display_size.x / 40 ), { display_size.x * 0.25f, display_size.y * 0.5f },
                 Alignment::CENTER, 3.f, txt_color );

    render_text( "Press <Q> key to quit", static_cast<int>( display_size.x / 40 ), { display_size.x * 0.25f, ( display_size.y * 0.5f ) + 100.f },
                 Alignment::CENTER, 3.f, txt_color );

    render_text( "Press <S> key for settings", static_cast<int>( display_size.x / 40 ), { display_size.x * 0.25f, ( display_size.y * 0.5f ) + 200.f },
                 Alignment::CENTER, 3.f, txt_color );
  }
}

void RenderMenuSystem::render_settings_search_bar()
{
  const float clear_button_width = ImGui::CalcTextSize( "Clear" ).x + ImGui::GetStyle().FramePadding.x * 2.f;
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

void RenderMenuSystem::flush_settings_section()
{
  if ( not m_pending_section.empty() )
  {
    ImGui::SeparatorText( m_pending_section.c_str() );
    m_pending_section.clear();
  }
  m_any_setting_shown = true;
}

namespace
{

//! @brief One row of the settings menu: a single setting, or the int settings sharing a group, drawn as one vertical slider row.
struct SettingsRow
{
  //! @brief The group name; empty for a single setting.
  std::string group;
  //! @brief Indices into the frame's settings list.
  std::vector<std::size_t> members;
};

//! @brief A settings menu section and its rows, in display order.
struct SettingsSection
{
  //! @brief The section header text.
  std::string name;
  //! @brief The section's rows.
  std::vector<SettingsRow> rows;
};

//! @brief Arrange the settings into sections, sorted by name. Settings with no section are left out. Within a section, rows keep
//! the order of settings. Int settings sharing a group become one row, placed where the group's first member appears; a grouped
//! setting that isn't an int setting gets a row of its own.
//! @param settings the settings, in display order
//! @return std::vector<SettingsSection> the sections, in display order
std::vector<SettingsSection> arrange_settings( const std::vector<Sys::PersistSystem::SettingRef> &settings )
{
  std::vector<SettingsSection> sections;
  for ( std::size_t i = 0; i < settings.size(); ++i )
  {
    const auto &setting = *settings[i].component;
    const auto &section = setting.get_section();
    if ( section.empty() ) continue;

    auto section_it = std::ranges::find( sections, section, &SettingsSection::name );
    if ( section_it == sections.end() ) { section_it = sections.insert( sections.end(), SettingsSection{ .name = section, .rows = {}, } ); }
    auto &rows = section_it->rows;

    const auto &group = setting.get_group();
    const bool grouped = not group.empty() and settings[i].vslider_setting != nullptr;
    auto row_it = grouped ? std::ranges::find( rows, group, &SettingsRow::group ) : rows.end();
    if ( row_it == rows.end() ) { rows.push_back( SettingsRow{ .group = grouped ? group : std::string{}, .members = { i }, } ); }
    else { row_it->members.push_back( i ); }
  }
  std::ranges::stable_sort( sections, {}, &SettingsSection::name );
  return sections;
}

} // namespace

void RenderMenuSystem::render_settings( sf::Time dt, const PersistSystem &persist_sys )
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
  render_settings_widgets( dt, title_text.getLocalBounds(), persist_sys );
}

void RenderMenuSystem::render_settings_widgets( sf::Time dt, sf::FloatRect title_text_dimensions, const PersistSystem &persist_sys )
{
  auto padding_px = 10.f;

  // need to make sure we call Update() and Render() every frame
  ImGui::SFML::Update( m_window, dt );
  ImGui::Begin( "Settings", nullptr, kImGuiWindowOptions );
  bool settings_list_open = false;
  try
  {
    // keep imgui window in sync with display resolution updates
    auto &display_resolution = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg() );
    const float kFontScaleFactor = 1280.f;

    ImVec2 window_size = ImVec2( static_cast<float>( display_resolution.x ) - padding_px,
                                 static_cast<float>( display_resolution.y ) - ( title_text_dimensions.size.y * 2 ) - padding_px );
    ImGui::SetWindowSize( "Settings", window_size );
    ImGui::SetWindowPos( "Settings", ImVec2( padding_px, title_text_dimensions.size.y * 2 ) );
    ImGui::SetWindowFontScale( static_cast<float>( display_resolution.x ) / kFontScaleFactor );

    // search bar stays above the scrolling settings list
    render_settings_search_bar();
    ImGui::BeginChild( "##settings_list" );
    settings_list_open = true;
    m_pending_section.clear();
    m_section_matches = false;
    m_any_setting_shown = false;

    std::vector<PersistSystem::SettingRef> settings;
    persist_sys.for_each_setting( [&settings]( const PersistSystem::SettingRef &setting ) { settings.push_back( setting ); } );
    // the label shown is the hint, so also match the class name, which the hint may not contain
    const auto filter_matches = [this]( const Cmp::Persist::IBasePersistent &setting )
    { return settings_filter_matches( setting.get_hint() ) or settings_filter_matches( setting.class_name() ); };

    for ( const auto &section : arrange_settings( settings ) )
    {
      begin_settings_section( section.name );
      for ( const auto &row : section.rows )
      {
        if ( row.group.empty() )
        {
          auto &setting = *settings[row.members.front()].component;
          if ( not filter_matches( setting ) ) continue;
          flush_settings_section();
          setting.render_widget();
          continue;
        }

        // a group is shown whole if its title or any member matches
        std::vector<Cmp::Persist::BasePersistent<int> *> members;
        std::string group_hint;
        bool matches = settings_filter_matches( row.group );
        for ( const auto index : row.members )
        {
          const auto &setting = settings[index];
          members.push_back( setting.vslider_setting );
          matches = matches or filter_matches( *setting.component );
          if ( group_hint.empty() ) { group_hint = setting.component->get_group_hint(); }
        }
        if ( not matches ) continue;
        flush_settings_section();
        ImGui::TextUnformatted( row.group.c_str() );
        if ( not group_hint.empty() ) { ImGui::TextDisabled( "%s", group_hint.c_str() ); }
        render_vslider_row( members );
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

void RenderMenuSystem::render_vslider_row( std::span<Cmp::Persist::BasePersistent<int> *const> settings )
{
  // every column is as wide as the widest slider or label, so the sliders sit at equal x intervals
  const ImVec2 slider_size( 48.0f, 160.0f );
  float column_width = slider_size.x;
  for ( auto *setting : settings )
    column_width = std::max( column_width, ImGui::CalcTextSize( setting->get_hint_ptr()->c_str() ).x );
  column_width += ImGui::GetStyle().ItemSpacing.x;

  const float row_start_x = ImGui::GetCursorPosX();
  for ( std::size_t i = 0; i < settings.size(); ++i )
  {
    auto &setting = *settings[i];
    const float column_x = row_start_x + column_width * static_cast<float>( i );
    if ( i > 0 ) ImGui::SameLine( column_x );
    ImGui::PushID( &setting );
    ImGui::BeginGroup();
    // centre the slider and its label within the column
    ImGui::SetCursorPosX( column_x + ( column_width - slider_size.x ) * 0.5f );
    Utils::imgui_step_vslider( "##vslider", slider_size, setting.get_value_ptr(), setting.get_min_value_ptr(), setting.get_max_value_ptr(),
                               setting.get_format().empty() ? "%d" : setting.get_format().c_str(), 1 );
    const char *label = setting.get_hint_ptr()->c_str();
    ImGui::SetCursorPosX( column_x + ( column_width - ImGui::CalcTextSize( label ).x ) * 0.5f );
    ImGui::TextUnformatted( label );
    ImGui::EndGroup();
    ImGui::PopID();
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