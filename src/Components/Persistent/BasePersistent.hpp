#ifndef SRC_COMPONENTS_PERSISTENT_BASEPERSISTENT_HPP__
#define SRC_COMPONENTS_PERSISTENT_BASEPERSISTENT_HPP__

#include <Components/Persistent/IBasePersistent.hpp>

#include <imgui.h>
#include <nlohmann/json_fwd.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <source_location>
#include <string>
#include <type_traits>
#include <utility>

namespace Game::Cmp::Persist
{

//! @brief Log helper that tags a message with its call site.
//! @note Defined in BasePersistent.cpp.
//! @param msg the message to log
//! @param loc call site info, defaults to the caller's location
void log_msg( const std::string &msg, const std::source_location &loc = std::source_location::current() );

//! @brief Base class for every persistent component: holds the settings menu fields (longhint, inlinehint, section,
//! developer_only, group) and the ImGui helpers the components' render_widget() implementations share.
//! @details Derived classes implement class_name(), serialize(), deserialize() and render_widget(), calling
//! serialize_menu_fields() and deserialize_menu_fields() to write and read the menu fields.
//! @note These types should be added to the registry as context variables. If added as
//! components to entities instead, they will be destroyed on game reset and lose their values.
class BasePersistent : public IBasePersistent
{
public:
  //! @copydoc IBasePersistent::get_longhint
  [[nodiscard]] const std::string &get_longhint() const override
  {
    return m_longhint;
  }
  //! @copydoc IBasePersistent::get_inlinehint
  [[nodiscard]] const std::string &get_inlinehint() const override
  {
    return m_inlinehint;
  }
  //! @copydoc IBasePersistent::get_section
  [[nodiscard]] const std::string &get_section() const override
  {
    return m_section;
  }
  //! @copydoc IBasePersistent::set_section
  void set_section( std::string section ) override
  {
    m_section = std::move( section );
  }
  //! @copydoc IBasePersistent::is_developer_only
  [[nodiscard]] bool is_developer_only() const override
  {
    return m_developer_only;
  }
  //! @copydoc IBasePersistent::get_group
  [[nodiscard]] const std::string &get_group() const override
  {
    return m_group;
  }

protected:
  //! @brief Multiplier applied to the step when Ctrl is held while clicking a -/+ button of step_slider().
  static constexpr int kStepCtrlMultiplier = 10;
  //! @brief Width (px) of the empty spacer column between the widget and the label in labelled_row().
  static constexpr float kLabelledRowSpacerPx = 5.f;

  //! @brief Write section, developer_only and (if set) longhint, inlinehint and group into json_data.
  //! @param json_data the json object being serialized
  void serialize_menu_fields( nlohmann::json &json_data ) const;
  //! @brief Read longhint, inlinehint, section, developer_only and group from json_data; missing keys reset to defaults.
  //! @param json_data the json object being deserialized
  void deserialize_menu_fields( const nlohmann::json &json_data );

  //! @brief The smallest increment a printf-style float format displays, e.g. "%.1f" -> 0.1, "%.0f" -> 1, "%.3f pixels" -> 0.001.
  //! @param fmt the slider's format string
  //! @return 10^-precision, or 0.001 when the format has no explicit precision.
  static float format_step( const char *fmt );

  //! @brief A slider followed by -/+ buttons, laid out within `total_width` and without a visible label.
  //! @details The buttons repeat while held and step by kStepCtrlMultiplier x `step` while Ctrl is held.
  //! Ctrl+click on the slider still allows typing an exact value.
  //! @param id unique ImGui id for this widget (the text is not rendered)
  //! @return true if the value changed this frame
  template <typename T>
  static bool step_slider( const char *id, T *value, const T *min, const T *max, const char *fmt, T step, float total_width );

  //! @brief Render a widget and its label as a one-row, three-column table: the widget in a fixed-width first column
  //! (the usual item width, so consecutive rows line up), an empty kLabelledRowSpacerPx spacer column, and the
  //! label in a stretched last column, wrapped at its edge. This object's address is the row's ImGui id.
  //! @param label the text shown in the last column
  //! @param draw_widget callable taking the first column's width (float) and drawing the widget without a visible label
  template <typename DrawWidget>
  void labelled_row( const char *label, DrawWidget &&draw_widget );

  //! @brief longer description shown above the widget; in a group, set on exactly one member
  std::string m_longhint;
  //! @brief text shown on the same line as the widget, to its right
  std::string m_inlinehint;
  //! @brief settings menu section this setting is listed under; empty means it is not listed
  std::string m_section;
  //! @brief true if this setting is meant for developers only
  bool m_developer_only{ false };
  //! @brief settings menu group; settings in a section sharing a group are listed together under the group name
  std::string m_group;

private:
  //! @brief The ImGuiDataType matching T, for ImGui::SliderScalar.
  template <typename T>
  static constexpr ImGuiDataType imgui_data_type();

  //! @brief Move `value` one step towards `max` (up) or `min` (down), clamped to the range without integer wrap-around.
  //! Floats are snapped to a multiple of `step` so repeated presses don't accumulate rounding error.
  template <typename T>
  static T step_value( T value, T min, T max, T step, bool up );
};

template <typename T>
constexpr ImGuiDataType BasePersistent::imgui_data_type()
{
  if constexpr ( std::is_same_v<T, float> )
    return ImGuiDataType_Float;
  else if constexpr ( std::is_same_v<T, double> )
    return ImGuiDataType_Double;
  else if constexpr ( std::is_same_v<T, std::uint8_t> )
    return ImGuiDataType_U8;
  else if constexpr ( std::is_same_v<T, std::uint16_t> )
    return ImGuiDataType_U16;
  else if constexpr ( std::is_same_v<T, std::uint32_t> )
    return ImGuiDataType_U32;
  else if constexpr ( std::is_same_v<T, std::uint64_t> )
    return ImGuiDataType_U64;
  else if constexpr ( std::is_same_v<T, std::int8_t> )
    return ImGuiDataType_S8;
  else if constexpr ( std::is_same_v<T, std::int16_t> )
    return ImGuiDataType_S16;
  else if constexpr ( std::is_same_v<T, std::int32_t> )
    return ImGuiDataType_S32;
  else if constexpr ( std::is_same_v<T, std::int64_t> )
    return ImGuiDataType_S64;
  else
    static_assert( sizeof( T ) == 0, "BasePersistent::step_slider: unsupported type" );
}

template <typename T>
T BasePersistent::step_value( T value, T min, T max, T step, bool up )
{
  if constexpr ( std::is_floating_point_v<T> )
  {
    T next = up ? value + step : value - step;
    next = std::round( next / step ) * step;
    return std::clamp( next, min, max );
  }
  else
  {
    if ( up ) return ( value >= max or max - value <= step ) ? max : static_cast<T>( value + step );
    return ( value <= min or value - min <= step ) ? min : static_cast<T>( value - step );
  }
}

template <typename T>
bool BasePersistent::step_slider( const char *id, T *value, const T *min, const T *max, const char *fmt, T step, float total_width )
{
  const ImGuiStyle &style = ImGui::GetStyle();
  const float button_size = ImGui::GetFrameHeight();
  const float buttons_width = 2.f * ( button_size + style.ItemInnerSpacing.x );

  ImGui::PushID( id );
  ImGui::SetNextItemWidth( std::max( 1.f, total_width - buttons_width ) );
  bool changed = ImGui::SliderScalar( "##slider", imgui_data_type<T>(), value, min, max, fmt );

  const T applied_step = ImGui::GetIO().KeyCtrl ? static_cast<T>( step * kStepCtrlMultiplier ) : step;
  ImGui::PushItemFlag( ImGuiItemFlags_ButtonRepeat, true );
  ImGui::SameLine( 0.f, style.ItemInnerSpacing.x );
  if ( ImGui::Button( "-", ImVec2( button_size, button_size ) ) )
  {
    *value = step_value( *value, *min, *max, applied_step, false );
    changed = true;
  }
  ImGui::SameLine( 0.f, style.ItemInnerSpacing.x );
  if ( ImGui::Button( "+", ImVec2( button_size, button_size ) ) )
  {
    *value = step_value( *value, *min, *max, applied_step, true );
    changed = true;
  }
  ImGui::PopItemFlag();
  ImGui::PopID();
  return changed;
}

template <typename DrawWidget>
void BasePersistent::labelled_row( const char *label, DrawWidget &&draw_widget )
{
  const float widget_width = ImGui::CalcItemWidth();
  ImGui::PushID( this );
  if ( ImGui::BeginTable( "##labelled_row", 3 ) )
  {
    ImGui::TableSetupColumn( "##widget", ImGuiTableColumnFlags_WidthFixed, widget_width );
    ImGui::TableSetupColumn( "##spacer", ImGuiTableColumnFlags_WidthFixed, kLabelledRowSpacerPx );
    ImGui::TableSetupColumn( "##label", ImGuiTableColumnFlags_WidthStretch );
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex( 0 );
    draw_widget( ImGui::GetContentRegionAvail().x );
    ImGui::TableSetColumnIndex( 2 );
    ImGui::AlignTextToFramePadding();
    ImGui::TextWrapped( "%s", label );
    ImGui::EndTable();
  }
  ImGui::PopID();
}

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_BASEPERSISTENT_HPP__
