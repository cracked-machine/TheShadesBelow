#include <Components/Persistent/BasePersistentScalar.hpp>
#include <algorithm>
#include <cstdint>
#include <imgui.h>
#include <limits>
#include <nlohmann/json.hpp>

namespace Game::Cmp::Persist
{

template <typename T>
BasePersistentScalar<T>::BasePersistentScalar( T value_in, T min_value_in, T max_value_in )
    : value( value_in ),
      min_value( min_value_in ),
      max_value( max_value_in )
{
}

template <typename T>
nlohmann::json BasePersistentScalar<T>::serialize() const
{
  nlohmann::json json_data;
  if constexpr ( std::is_same_v<T, bool> )
  {
    // booleans have no range or format, only a value and a label
    json_data["type"] = "bool";
    json_data["value"] = value;
    serialize_menu_fields( json_data );
    return json_data;
  }
  if constexpr ( std::is_floating_point_v<T> ) { json_data["type"] = "float"; }
  else if constexpr ( std::is_integral_v<T> ) { json_data["type"] = "int"; }
  json_data["value"] = value;
  json_data["min_value"] = min_value;
  json_data["max_value"] = max_value;
  json_data["format"] = format;
  serialize_menu_fields( json_data );
  return json_data;
}

template <typename T>
void BasePersistentScalar<T>::deserialize( const nlohmann::json &json_data )
{
  if constexpr ( std::is_same_v<T, bool> )
  {
    // booleans have no range or format, only a value and a label
    if ( json_data.contains( "value" ) and json_data["value"].is_boolean() ) value = json_data["value"].get<bool>();
    deserialize_menu_fields( json_data );
    return;
  }

  if ( json_data.contains( "value" ) and json_data["value"].is_number() ) value = json_data["value"].get<T>();

  if ( json_data.contains( "min_value" ) and json_data["min_value"].is_number() ) { min_value = json_data["min_value"].get<T>(); }

  if ( json_data.contains( "max_value" ) and json_data["max_value"].is_number() ) { max_value = json_data["max_value"].get<T>(); }

  if ( json_data.contains( "format" ) )
  {
    if ( json_data["format"].is_string() ) { format = json_data["format"].get<std::string>(); }
  }
  else { log_msg( "format field NOT found in json" ); }

  if ( format.empty() ) { log_msg( "InvalidJSONField: 'format' for " + class_name() ); }
  deserialize_menu_fields( json_data );
}

template <typename T>
void BasePersistentScalar<T>::render_widget()
{
  const char *label = m_inlinehint.c_str();

  // widget in the first table column, the inline hint in the second
  auto labelled_slider = [&]( auto *value, const auto *min, const auto *max, const char *fmt, auto step )
  { labelled_row( label, [&]( float width ) { step_slider( "##value", value, min, max, fmt, step, width ); } ); };

  if constexpr ( std::is_same_v<T, bool> )
  {
    // a checkbox is narrow, so its inline hint follows it directly rather than after the widget column
    ImGui::PushID( this );
    ImGui::Checkbox( "##value", get_value_ptr() );
    if ( not m_inlinehint.empty() )
    {
      ImGui::SameLine();
      ImGui::TextWrapped( "%s", label );
    }
    ImGui::PopID();
  }
  else if constexpr ( std::is_same_v<T, float> )
  {
    const char *fmt = format.empty() ? "%.3f" : format.c_str();
    labelled_slider( get_value_ptr(), get_min_value_ptr(), get_max_value_ptr(), fmt, format_step( fmt ) );
  }
  else if constexpr ( std::is_same_v<T, uint8_t> or std::is_same_v<T, uint16_t> or std::is_same_v<T, int32_t> or std::is_same_v<T, int> )
  {
    const char *fmt = format.empty() ? "%d" : format.c_str();
    labelled_slider( get_value_ptr(), get_min_value_ptr(), get_max_value_ptr(), fmt, T{ 1 } );
  }
  else if constexpr ( std::is_same_v<T, uint32_t> )
  {
    const char *fmt = format.empty() ? "%u" : format.c_str();
    labelled_slider( get_value_ptr(), get_min_value_ptr(), get_max_value_ptr(), fmt, T{ 1 } );
  }
  else if constexpr ( std::is_same_v<T, uint64_t> )
  {
    const char *fmt = format.empty() ? "%llu" : format.c_str();
    // ImGui requires max_value <= IM_U64_MAX / 2 for sliders
    constexpr uint64_t imgui_max_limit = std::numeric_limits<uint64_t>::max() / 2;
    uint64_t clamped_max = std::min( max_value, imgui_max_limit );
    labelled_slider( get_value_ptr(), get_min_value_ptr(), &clamped_max, fmt, T{ 1 } );
  }
  else if constexpr ( std::is_same_v<T, int64_t> )
  {
    const char *fmt = format.empty() ? "%lld" : format.c_str();
    // ImGui requires max_value <= IM_S64_MAX / 2 for sliders
    constexpr int64_t imgui_max_limit = std::numeric_limits<int64_t>::max() / 2;
    int64_t clamped_max = std::min( max_value, imgui_max_limit );
    labelled_slider( get_value_ptr(), get_min_value_ptr(), &clamped_max, fmt, T{ 1 } );
  }
  else
  {
    // Fallback for unsupported types - just show the value as text
    ImGui::Text( "%s: (unsupported type)", label );
  }
}

// Explicit instantiations
template class BasePersistentScalar<bool>;
template class BasePersistentScalar<float>;
template class BasePersistentScalar<int>;
template class BasePersistentScalar<int64_t>;
template class BasePersistentScalar<uint8_t>;
template class BasePersistentScalar<uint16_t>;
template class BasePersistentScalar<uint32_t>;
template class BasePersistentScalar<uint64_t>;

} // namespace Game::Cmp::Persist