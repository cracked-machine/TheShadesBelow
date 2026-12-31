#ifndef SRC_COMPONENTS_PERSISTENT_BASEPERSISTENTVECTOR2F_HPP__
#define SRC_COMPONENTS_PERSISTENT_BASEPERSISTENTVECTOR2F_HPP__

#include <SFML/System/Vector2.hpp>
#include <Utils/ImGuiStepSlider.hpp>
#include <imgui.h>
#include <Components/Persistent/IBasePersistent.hpp>
#include <nlohmann/json.hpp>

#include <string>
#include <utility>

namespace Game::Cmp::Persist
{

//! @brief Base for a persistent, tunable sf::Vector2f setting (res/json/persist.json "type": "sf::Vector2f").
//! @details "value" is an {x, y} object; "min_value"/"max_value" are scalars bounding both axes.
//! Derived classes only supply a default constructor passing their class name, which is the persist.json key.
class BasePersistentVector2f : public sf::Vector2f, public IBasePersistent
{
public:
  //! @brief Construct with a zero vector.
  //! @param name the class name used for persistence/registry lookup
  explicit BasePersistentVector2f( std::string name )
      : m_name( std::move( name ) )
  {
  }

  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name
  [[nodiscard]] std::string class_name() const override { return m_name; }

  //! @brief Render an x slider and a y slider, each with -/+ step buttons, side by side in the first table column, and the
  //! label wrapped in the second (see Utils::imgui_labelled_row).
  void render_widget() override
  {
    const char *label = m_hint.empty() ? m_name.c_str() : m_hint.c_str();
    const char *fmt = m_format.empty() ? "%.3f" : m_format.c_str();
    const float step = Utils::imgui_format_step( fmt );
    Utils::imgui_labelled_row( this, label, [&]( float width )
    {
      const float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
      const float component_width = ( width - spacing ) * 0.5f;
      Utils::imgui_step_slider_body( "x", &x, &m_min_value, &m_max_value, fmt, step, component_width );
      ImGui::SameLine( 0.f, spacing );
      Utils::imgui_step_slider_body( "y", &y, &m_min_value, &m_max_value, fmt, step, component_width );
    } );
  }

  //! @brief Deserialise this vector from json (res/json/persist.json).
  //! @param json_data json object expected to contain a "value" object with x/y keys
  void deserialize( const nlohmann::json &json_data ) override
  {
    if ( json_data.contains( "value" ) and json_data["value"].is_object() )
    {
      x = json_data["value"].value( "x", 0.f );
      y = json_data["value"].value( "y", 0.f );
    }
    m_min_value = json_data.value( "min_value", 0.f );
    m_max_value = json_data.value( "max_value", 0.f );
    m_hint = json_data.value( "hint", std::string{} );
    m_format = json_data.value( "format", std::string{} );
    deserialize_menu_fields( json_data );
  }

  //! @brief Serialise this vector to json (res/json/persist.json).
  //! @return nlohmann::json json object containing the type, x/y value, bounds, hint, format and settings menu fields
  [[nodiscard]] nlohmann::json serialize() const override
  {
    nlohmann::json json_data;
    json_data["type"] = "sf::Vector2f";
    json_data["value"]["x"] = x;
    json_data["value"]["y"] = y;
    json_data["min_value"] = m_min_value;
    json_data["max_value"] = m_max_value;
    json_data["hint"] = m_hint;
    json_data["format"] = m_format;
    serialize_menu_fields( json_data );
    return json_data;
  }

private:
  //! @brief The class name used for persistence/registry lookup.
  std::string m_name;
  //! @brief Lower bound for both axes.
  float m_min_value{ 0.f };
  //! @brief Upper bound for both axes.
  float m_max_value{ 0.f };
  //! @brief ImGui format string used to display each axis.
  std::string m_format;
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_BASEPERSISTENTVECTOR2F_HPP__
