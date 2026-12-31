#ifndef SRC_COMPONENTS_PERSISTENT_DISPLAYRESOLUTION_HPP__
#define SRC_COMPONENTS_PERSISTENT_DISPLAYRESOLUTION_HPP__

#include <SFML/System/Vector2.hpp>
#include <Utils/ImGuiStepSlider.hpp>
#include <imgui.h>
#include <Components/Persistent/IBasePersistent.hpp>
#include <nlohmann/json.hpp>

#include <array>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
namespace Game::Cmp::Persist
{

//! @brief Persistent window/screen resolution setting, stored as an sf::Vector2u (width, height).
//! @note Changing the resolution in the settings menu doesn't apply it straight away: render_widget() only records the
//! choice, and Sys::RenderMenuSystem takes it with take_pending() once the ImGui frame has been rendered, then recreates the window.
class DisplayResolution : public sf::Vector2u, public IBasePersistent
{
public:
  //! @brief The resolutions offered in the settings menu.
  static constexpr std::array<sf::Vector2u, 8> kResolutions{ {
      { 1920, 1080 },
      { 1680, 1050 },
      { 1600, 900 },
      { 1440, 900 },
      { 1366, 768 },
      { 1280, 720 },
      { 1024, 768 },
      { 800, 600 },
  } };

  //! @brief Construct with a zero-initialized resolution.
  DisplayResolution() = default;
  //! @brief Construct from explicit width/height values.
  //! @param width resolution width in pixels
  //! @param height resolution height in pixels
  DisplayResolution( unsigned int width, unsigned int height )
      : sf::Vector2u( width, height ) {};
  //! @brief Construct from an existing sf::Vector2u.
  //! @param vec the resolution as an sf::Vector2u
  DisplayResolution( sf::Vector2u vec )
      : sf::Vector2u( vec ) {};

  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "DisplayResolution"
  [[nodiscard]] std::string class_name() const override { return "DisplayResolution"; }

  //! @brief Get a human-readable "x: <x> y: <y>" representation of the resolution.
  //! @return std::string& the formatted resolution string
  std::string &get_value()
  {
    std::stringstream ss;
    ss << "x: " << x << " y: " << y;
    static std::string str = ss.str();
    return str;
  };

  //! @brief Deserialize the resolution from json (res/json/persist.json), falling back
  //! to a low default resolution if the stored value is unreasonably small.
  //! @param json_data the json object to read the "value" field from
  void deserialize( const nlohmann::json &json_data ) override
  {
    if ( json_data.contains( "value" ) && json_data["value"].is_object() )
    {
      unsigned int new_x = json_data["value"].value( "x", 0u );
      unsigned int new_y = json_data["value"].value( "y", 0u );

      // we cannot use 0,0 as a resolution, so clamp to a fallback default,
      // use a silly low resolution so its obvious that something is wrong
      if ( new_x < 800 && new_y < 600 )
      {
        x = 800;
        y = 600;
      }
      else
      {
        x = new_x;
        y = new_y;
      }
    }
    m_hint = json_data.value( "hint", std::string{} );
    deserialize_menu_fields( json_data );
  }

  //! @brief Serialize the resolution to json (res/json/persist.json).
  //! @return nlohmann::json object with "type" set to "sf::Vector2u" and "value" holding x/y
  [[nodiscard]] nlohmann::json serialize() const override
  {
    nlohmann::json json_data;
    json_data["type"] = "sf::Vector2u";
    json_data["value"]["x"] = x;
    json_data["value"]["y"] = y;
    json_data["hint"] = m_hint;
    serialize_menu_fields( json_data );
    return json_data;
  }


  //! @brief Draw a combobox of kResolutions. A new choice is only recorded, see take_pending().
  void render_widget() override
  {
    const char *label = m_hint.empty() ? "Display Resolution" : m_hint.c_str();
    auto name_of = []( sf::Vector2u res ) { return std::to_string( res.x ) + "x" + std::to_string( res.y ); };
    // show the pending choice until it is applied, so the combo doesn't flick back for a frame
    const sf::Vector2u shown = m_pending.value_or( sf::Vector2u( x, y ) );
    Utils::imgui_labelled_row( this, label, [&]( float width )
    {
      ImGui::SetNextItemWidth( width );
      if ( ImGui::BeginCombo( "##value", name_of( shown ).c_str() ) )
      {
        for ( const auto &res : kResolutions )
        {
          const bool selected = res == shown;
          if ( ImGui::Selectable( name_of( res ).c_str(), selected ) and not selected ) { m_pending = res; }
          if ( selected ) { ImGui::SetItemDefaultFocus(); }
        }
        ImGui::EndCombo();
      }
    } );
  }

  //! @brief Take the resolution chosen in render_widget(), if any, clearing it.
  //! @return std::optional<sf::Vector2u> the chosen resolution, or std::nullopt if there's no change waiting
  std::optional<sf::Vector2u> take_pending() { return std::exchange( m_pending, std::nullopt ); }

private:
  //! @brief A resolution chosen in the settings menu but not yet applied.
  std::optional<sf::Vector2u> m_pending;
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_DISPLAYRESOLUTION_HPP__
