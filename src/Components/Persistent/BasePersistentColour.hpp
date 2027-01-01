#ifndef SRC_COMPONENTS_PERSISTENT_BASEPERSISTENTCOLOUR_HPP__
#define SRC_COMPONENTS_PERSISTENT_BASEPERSISTENTCOLOUR_HPP__

#include <SFML/Graphics/Color.hpp>
#include <imgui.h>
#include <Components/Persistent/BasePersistent.hpp>
#include <nlohmann/json.hpp>

#include <array>
#include <string>
#include <utility>

namespace Game::Cmp::Persist
{

//! @brief Base for a persistent sf::Color setting (res/json/persist.json "type": "sf::Color").
//! @details Derived classes only supply a default constructor passing their class name, which is used as the
//! persist.json key, and as the settings menu widget label when persist.json gives neither "longhint" nor "inlinehint".
class BasePersistentColour : public sf::Color, public BasePersistent
{
public:
  //! @brief Construct with the default sf::Color (transparent black).
  //! @param name the class name used for persistence/registry lookup
  explicit BasePersistentColour( std::string name )
      : m_name( std::move( name ) )
  {
  }

  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name
  [[nodiscard]] std::string class_name() const override { return m_name; }

  //! @brief Render an ImGui colour-edit widget bound to this colour's RGBA components.
  void render_widget() override
  {
    std::array<float, 4> colour = { static_cast<float>( r ) / 255.f, static_cast<float>( g ) / 255.f, static_cast<float>( b ) / 255.f,
                                    static_cast<float>( a ) / 255.f };
    bool changed = false;
    // most colours have no hints yet, so fall back to the class name rather than an unlabelled widget
    const bool no_hints = m_inlinehint.empty() and m_longhint.empty();
    const char *label = no_hints ? m_name.c_str() : m_inlinehint.c_str();
    labelled_row( label, [&]( float width )
    {
      ImGui::SetNextItemWidth( width );
      changed = ImGui::ColorEdit4( "##colour", colour.data() );
    } );
    if ( changed )
    {
      r = static_cast<uint8_t>( colour[0] * 255.f );
      g = static_cast<uint8_t>( colour[1] * 255.f );
      b = static_cast<uint8_t>( colour[2] * 255.f );
      a = static_cast<uint8_t>( colour[3] * 255.f );
    }
  }

  //! @brief Deserialise this colour from json (res/json/persist.json).
  //! @param json_data json object expected to contain a "value" object with r/g/b/a keys
  void deserialize( const nlohmann::json &json_data ) override
  {
    if ( json_data.contains( "value" ) and json_data["value"].is_object() )
    {
      r = json_data["value"].value( "r", 0u );
      g = json_data["value"].value( "g", 0u );
      b = json_data["value"].value( "b", 0u );
      a = json_data["value"].value( "a", 0u );
    }
    deserialize_menu_fields( json_data );
  }

  //! @brief Serialise this colour to json (res/json/persist.json).
  //! @return nlohmann::json json object containing the type and r/g/b/a value
  [[nodiscard]] nlohmann::json serialize() const override
  {
    nlohmann::json json_data;
    json_data["type"] = "sf::Color";
    json_data["value"]["r"] = r;
    json_data["value"]["g"] = g;
    json_data["value"]["b"] = b;
    json_data["value"]["a"] = a;
    serialize_menu_fields( json_data );
    return json_data;
  }

private:
  //! @brief The class name used for persistence/registry lookup and the widget label.
  std::string m_name;
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_BASEPERSISTENTCOLOUR_HPP__
