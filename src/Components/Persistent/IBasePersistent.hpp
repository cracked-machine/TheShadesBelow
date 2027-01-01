#ifndef SRC_COMPONENTS_PERSISTENT_IBASEPERSISTENT_HPP__
#define SRC_COMPONENTS_PERSISTENT_IBASEPERSISTENT_HPP__

#include <nlohmann/json_fwd.hpp>
#include <string>

namespace Game::Cmp::Persist
{

//! @brief Abstract interface of every persistent component: serialization to/from res/json/persist.json, the settings
//! menu widget, and the settings menu fields (longhint, inlinehint, section, developer_only, group).
//! @details Sys::PersistSystem holds each component as an IBasePersistent pointer, so it can load, save and list them
//! in the settings menu without knowing their concrete types.
//! @note Holds no data: BasePersistent implements the menu fields and is the base class for every component.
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

  //! @brief Get the longer description shown above the widget. In a group, exactly one member has one and the group shows
  //! it (checked by scripts/validate_json.py).
  //! @return const std::string& the long hint, may be empty
  [[nodiscard]] virtual const std::string &get_longhint() const = 0;
  //! @brief Get the text shown on the same line as the widget, to its right.
  //! @return const std::string& the inline hint, may be empty
  [[nodiscard]] virtual const std::string &get_inlinehint() const = 0;
  //! @brief Get the settings menu section this setting is listed under; empty means it is not listed.
  //! @return const std::string& the section name
  [[nodiscard]] virtual const std::string &get_section() const = 0;
  //! @brief Set the settings menu section, for settings that are not loaded from persist.json.
  //! @param section the section name
  virtual void set_section( std::string section ) = 0;
  //! @brief Check whether this setting is meant for developers only.
  //! @return bool true if developer only
  [[nodiscard]] virtual bool is_developer_only() const = 0;
  //! @brief Get the settings menu group; settings in a section sharing a group are listed together under the group name.
  //! @return const std::string& the group name, empty if not grouped
  [[nodiscard]] virtual const std::string &get_group() const = 0;
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_IBASEPERSISTENT_HPP__
