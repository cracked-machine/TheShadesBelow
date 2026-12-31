#ifndef SRC_COMPONENTS_PERSISTENT_IBASEPERSISTENT_HPP__
#define SRC_COMPONENTS_PERSISTENT_IBASEPERSISTENT_HPP__

#include <nlohmann/json_fwd.hpp>
#include <string>
#include <utility>

namespace Game::Cmp::Persist
{

//! @brief Base for every persistent component: serialization to/from res/json/persist.json, plus the settings menu fields
//! (hint, section, developer_only, group, group_hint) that every component shares.
//! @details Sys::PersistSystem holds each component as an IBasePersistent pointer, so it can load, save and list them
//! in the settings menu without knowing their concrete types.
//! @note Derived classes write and read "hint" themselves, since whether it is required varies by type; the other menu
//! fields are handled by serialize_menu_fields() and deserialize_menu_fields().
class IBasePersistent
{
public:
  //! @brief polymorphic destructor for derived classes
  virtual ~IBasePersistent() = default;

  //! @brief Returns the class name, which is also the component's persist.json key.
  //! @return std::string The name of the implementing class
  [[nodiscard]] virtual std::string class_name() const = 0;

  //! @brief Restore the component's state from its persist.json entry.
  //! @param json_data The JSON object containing the serialized data to be loaded
  //! @note May throw exceptions if the JSON data is malformed or incompatible
  virtual void deserialize( const nlohmann::json &json_data ) = 0;

  //! @brief Serialize the component to its persist.json entry.
  //! @return nlohmann::json A JSON object containing the serialized component data.
  [[nodiscard]] virtual nlohmann::json serialize() const = 0;

  //! @brief Renders the ImGui widget used to view/edit this component's value.
  virtual void render_widget() = 0;

  //! @brief Get the human-readable hint, shown as the settings menu label.
  //! @return const std::string& the hint string, may be empty
  [[nodiscard]] const std::string &get_hint() const { return m_hint; }
  //! @brief Get the settings menu section this setting is listed under; empty means it is not listed.
  //! @return const std::string& the section name
  [[nodiscard]] const std::string &get_section() const { return m_section; }
  //! @brief Set the settings menu section, for settings that are not loaded from persist.json.
  //! @param section the section name
  void set_section( std::string section ) { m_section = std::move( section ); }
  //! @brief Check whether this setting is meant for developers only.
  //! @return bool true if developer only
  [[nodiscard]] bool is_developer_only() const { return m_developer_only; }
  //! @brief Get the settings menu group; int settings sharing a group are shown together as one vertical slider row.
  //! @return const std::string& the group name, empty if not grouped
  [[nodiscard]] const std::string &get_group() const { return m_group; }
  //! @brief Get the subtitle shown under the group title.
  //! @return const std::string& the group hint, may be empty
  [[nodiscard]] const std::string &get_group_hint() const { return m_group_hint; }

protected:
  //! @brief Write section, developer_only and (if set) group/group_hint into json_data.
  //! @param json_data the json object being serialized
  void serialize_menu_fields( nlohmann::json &json_data ) const;
  //! @brief Read section, developer_only, group and group_hint from json_data; missing keys reset to defaults.
  //! @param json_data the json object being deserialized
  void deserialize_menu_fields( const nlohmann::json &json_data );

  //! @brief human-readable hint string shown as the settings menu label
  std::string m_hint;
  //! @brief settings menu section this setting is listed under; empty means it is not listed
  std::string m_section;
  //! @brief true if this setting is meant for developers only
  bool m_developer_only{ false };
  //! @brief settings menu group; int settings sharing a group are shown together as one vertical slider row
  std::string m_group;
  //! @brief subtitle shown under the group title
  std::string m_group_hint;
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_IBASEPERSISTENT_HPP__
