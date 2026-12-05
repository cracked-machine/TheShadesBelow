#ifndef SRC_SYSTEMS_RENDER_RENDERMENUSYSTEM_HPP__
#define SRC_SYSTEMS_RENDER_RENDERMENUSYSTEM_HPP__

#include <Components/Persistent/BasePersistent.hpp>
#include <Systems/Render/RenderSystem.hpp>

#include <SFML/System/Time.hpp>
#include <imgui.h>

#include <span>
#include <string_view>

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
  //! @brief Helper struct for display settings options
  struct DisplaySettings
  {
    //! @brief List of available display resolutions. Initialised in the cpp file.
    static const std::vector<sf::Vector2u> resolutions;

    //! @brief ImGui-compatible getter for display resolutions
    //! @param data Unused; required by the ImGui combo box callback signature.
    //! @param idx Index into `resolutions`.
    //! @param out_text Set to the "WIDTHxHEIGHT" string for `resolutions[idx]`.
    //! @return true if `idx` was valid and `out_text` was set, false otherwise.
    static bool get( [[maybe_unused]] void *data, int idx, const char **out_text )
    {
      if ( idx < 0 || idx >= static_cast<int>( resolutions.size() ) ) return false;
      static std::string str;
      str = std::to_string( resolutions[idx].x ) + "x" + std::to_string( resolutions[idx].y );
      *out_text = str.c_str();
      return true;
    }
  };

  //! @brief Construct a new Render Menu System object
  RenderMenuSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
      : RenderSystem( reg, window, sound_bank )
  {
  }

  //! @brief Destroy the Render Menu System object
  ~RenderMenuSystem();

  //! @brief Render the title screen: background shaders plus the title and prompt text.
  void render_title();

  //! @brief Render the ImGui widgets for all persistent/tunable game settings (player, bomb, hazard, loot, NPC, audio, procgen). Handles
  //! a pending display-resolution change by deferring the window recreation until after the current ImGui frame has rendered.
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
  //! @brief Render a row of int settings as vertical sliders, each labelled underneath with its detail string.
  //! Every column is as wide as the widest slider or label, so the sliders sit at equal x intervals.
  //! @param settings The settings to show, left to right.
  void render_vslider_row( std::span<Cmp::Persist::BasePersistent<int> *const> settings );

  //! @brief Draw the settings search bar (text box plus "Clear" button) bound to m_settings_filter.
  void render_settings_search_bar();

  //! @brief Check a settings label against the search filter.
  //! @param text The label to test (a setting's detail or class name, or a block title)
  //! @return true if the filter is inactive, the current section's title matched, or the text matches
  [[nodiscard]] bool settings_filter_matches( std::string_view text ) const;

  //! @brief Start a new settings section. Its header is only drawn once a setting in it passes the filter.
  //! If the title itself matches the filter, every setting in the section is shown.
  //! @param title The section header text
  void begin_settings_section( const char *title );

  //! @brief Draw the pending section header (if any) and record that a setting is being shown.
  //! Call immediately before drawing any setting that passed the filter.
  void flush_settings_section();

  //! @brief Render the persist setting T's widget if its detail or class name passes the search filter.
  //! @tparam T The Cmp::Persist setting type
  template <typename T>
  void render_setting();

  //! @brief Search filter applied to the settings list, edited via the search bar.
  ImGuiTextFilter m_settings_filter;
  //! @brief Section header waiting to be drawn before the section's first visible setting; nullptr once drawn.
  const char *m_pending_section{ nullptr };
  //! @brief true if the current section's title matched the active filter, so all its settings are shown.
  bool m_section_matches{ false };
  //! @brief true once any setting has been drawn this frame; used to show a "no matches" hint.
  bool m_any_setting_shown{ false };
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_RENDER_RENDERMENUSYSTEM_HPP__
