#ifndef SRC_SYSTEMS_RENDER_RENDERMENUSYSTEM_HPP__
#define SRC_SYSTEMS_RENDER_RENDERMENUSYSTEM_HPP__

#include <Systems/PersistSystem.hpp>
#include <Systems/Render/RenderSystem.hpp>

#include <SFML/System/Time.hpp>
#include <imgui.h>

#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace Game::Sprites
{
class TitleScreenShader;
} // namespace Game::Sprites

namespace Game::Sys
{

//! @brief Renders the non-gameplay menu screens: the title screen, settings menu, defeat screen and victory screen.
class RenderMenuSystem : public RenderSystem
{
public:
  //! @brief Construct a new Render Menu System object
  RenderMenuSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
      : RenderSystem( reg, window, sound_bank )
  {
  }

  //! @brief Destroy the Render Menu System object
  ~RenderMenuSystem();

  //! @brief Render the title screen: background shaders plus the title and prompt text.
  void render_title();

  //! @brief Arrange the persistent settings into the settings menu's sections and rows. Call after
  //! PersistSystem::initialize_component_registry(), before render_settings(): the layout holds pointers to the components.
  //! @param persist_sys The source of the settings to list.
  void build_settings_layout( const PersistSystem &persist_sys );

  //! @brief Render the ImGui widgets for every persistent setting with a section, as arranged by build_settings_layout().
  //! Handles a pending display-resolution change by deferring the window recreation until after the current ImGui frame has
  //! rendered.
  //! @param dt
  //! @param title_text_dimensions Bounds of the "Settings" title text, used to position the ImGui window below it.
  void render_settings_widgets( sf::Time dt, sf::FloatRect title_text_dimensions );

  //! @brief Render the settings screen: title/hint text plus the settings ImGui widgets.
  //! @param dt
  void render_settings( sf::Time dt );

  //! @brief Render the defeat (game over) screen.
  void render_defeat_screen();

  //! @brief Render the game complete screen, shown once the player has found their horse.
  void render_game_complete_screen();

private:
  //! @brief One or more settings listed together. A named group (the settings' "group") is drawn as its name and group hint,
  //! followed by its settings indented; an ungrouped setting is a group of one with no name, drawn on its own.
  struct SettingsGroup
  {
    //! @brief The group name; empty for an ungrouped setting.
    std::string name;
    //! @brief The group's settings, top to bottom; never empty.
    std::vector<std::reference_wrapper<Cmp::Persist::IBasePersistent>> members;
  };

  //! @brief A settings menu section and its groups, in display order.
  struct SettingsSection
  {
    //! @brief The section header text.
    std::string name;
    //! @brief The section's groups.
    std::vector<SettingsGroup> groups;
  };

  //! @brief Draw the settings search bar (text box plus "Clear" button) bound to m_settings_filter.
  void render_settings_search_bar();

  //! @brief Check a settings label against the search filter.
  //! @param text The label to test (a setting's hint or class name, or a group title)
  //! @return true if the filter is inactive, the current section's title matched, or the text matches
  [[nodiscard]] bool settings_filter_matches( std::string_view text ) const;

  //! @brief Start a new settings section. Its header is only drawn once a setting in it passes the filter.
  //! If the title itself matches the filter, every setting in the section is shown.
  //! @param title The section header text
  void begin_settings_section( const std::string &title );

  //! @brief Draw the pending section header (if any) and record that a setting is being shown.
  //! Call immediately before drawing any setting that passed the filter.
  void flush_settings_section();

  //! @brief The settings menu's sections, sorted by name. Built by build_settings_layout().
  std::vector<SettingsSection> m_settings_layout;
  //! @brief Search filter applied to the settings list, edited via the search bar.
  ImGuiTextFilter m_settings_filter;
  //! @brief Section header waiting to be drawn before the section's first visible setting; empty once drawn.
  std::string m_pending_section;
  //! @brief true if the current section's title matched the active filter, so all its settings are shown.
  bool m_section_matches{ false };
  //! @brief true once any setting has been drawn this frame; used to show a "no matches" hint.
  bool m_any_setting_shown{ false };
  //! @brief The settings window's font scale this frame; section titles are drawn larger than it, then it is restored.
  float m_settings_font_scale{ 1.f };
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_RENDER_RENDERMENUSYSTEM_HPP__
