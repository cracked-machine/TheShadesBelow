#ifndef SRC_SYSTEMS_PERSISTSYSTEM_HPP__
#define SRC_SYSTEMS_PERSISTSYSTEM_HPP__

#include <Systems/BaseSystem.hpp>

#include <entt/entity/fwd.hpp>
#include <nlohmann/json_fwd.hpp>

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

// clang-format off
namespace Game::Events { struct LoadSettingsEvent; struct SaveSettingsEvent; }
namespace Game::Cmp::Persist { class IBasePersistent; }
// clang-format on

namespace Game::Sys
{

//! @brief Serializes and deserializes registered Cmp::Persist::IBasePersistent components to/from JSON,
//! so game settings and progress survive between sessions.
class PersistSystem : public BaseSystem
{
public:
  //! @brief Construct a new Persist System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  PersistSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Initializes the component registry for the persistent system.
  //! @note  You must call this function before calling `load_state()` or `save_state()`.
  void initialize_component_registry();

  //! @brief Loads the settings from persistent storage. See `kPersistFilePath`.
  //! @note Your scene must call `initialize_component_registry()` first.
  //! @throws std::runtime_error if the state file cannot be read or is corrupted
  //! @throws std::ios_base::failure if file I/O operations fail
  void load_state();

  //! @brief Saves the settings to persistent storage. See `kPersistFilePath`.
  //! @note Your scene must call `initialize_component_registry()` first.
  //! @throws std::ios_base::failure if file I/O operations fail
  void save_state();

  //! @brief Get every initialised persistent component, including the runtime-only components (see
  //! add_runtime_component()), in class name order.
  //! @note There is no iterable view on the ECS ctx so construct and return a vector.
  //! @return std::vector<std::reference_wrapper<Cmp::Persist::IBasePersistent>> the components
  [[nodiscard]] std::vector<std::reference_wrapper<Cmp::Persist::IBasePersistent>> get_settings() const;

  /// EVENTS
  //! @brief Event handler that forwards to save_state().
  //! @param event
  void on_save_settings_event( [[maybe_unused]] const Events::SaveSettingsEvent &event )
  {
    SPDLOG_DEBUG( "Save Settings Event received" );
    save_state();
  }

  //! @brief Event handler that forwards to load_state().
  //! @param event
  void on_load_settings_event( [[maybe_unused]] const Events::LoadSettingsEvent &event )
  {
    SPDLOG_DEBUG( "Load Settings Event received" );
    load_state();
  }

  //! @brief Add a persistent component to the registry's context if it doesn't already exist
  //! @tparam T
  //! @param reg
  template <typename T>
  static T &add( entt::registry &reg );

  //! @brief Add a persistent component with constructor arguments
  //! @tparam T
  //! @tparam Args
  //! @param reg
  //! @param args
  template <typename T, typename... Args>
  static T &add( entt::registry &reg, Args &&...args );

  //! @brief Get the persistent component object
  //! @tparam T
  //! @param reg
  //! @return T&
  template <typename T>
  static T &get( entt::registry &reg );

  //! @brief Write a single persistent component to storage, leaving every other key in the file untouched.
  //! @note Use this instead of `save_state()` when only one value has changed, so that unsaved
  //! in-memory settings changes are not written to disk as a side effect.
  //! @tparam T
  //! @param reg
  template <typename T>
  static void save_component( entt::registry &reg );

private:
  //! @brief Path to the JSON file used to load and save persistent component state.
  static constexpr const char *kPersistFilePath = "res/json/persist.json";

  //! @brief Reads and parses kPersistFilePath, keeping its key order, logging and returning std::nullopt on failure.
  static std::optional<nlohmann::ordered_json> load_json_file( const std::string &path );

  //! @brief Writes json to path, logging on failure.
  static void write_json_file( const std::string &path, const nlohmann::ordered_json &json_data );

  //! @brief Adds the uninitialised component to the registry and sets the serdes initialise function for the component T.
  //! @note  The component `initialise` functions are called by `initialize_component_registry()`.
  //! @tparam T
  template <typename T>
  void add_component();

  //! @brief Adds a component that isn't stored in persist.json (e.g. a runtime-generated seed) and lists it in the
  //! settings menu under section. It has no serdes functions.
  //! @tparam T the Cmp::Persist component type
  //! @tparam Args constructor argument types
  //! @param section the settings menu section to list it under
  //! @param args constructor arguments, used only if the component doesn't exist yet
  template <typename T, typename... Args>
  void add_runtime_component( std::string section, Args &&...args );

  struct ops
  {
    //! @brief Lazily creates the component in the registry, deserialises its initial value and sets component.
    std::function<void( const nlohmann::json & )> initialise;

    //! @brief The component in the registry; nullptr until initialise() runs, i.e. when persist.json had no entry for it
    //! at startup.
    Cmp::Persist::IBasePersistent *component{ nullptr };

    //! @brief true if added with add_runtime_component(): not stored in persist.json, so never saved.
    bool runtime_only{ false };
  };

  //! @brief Each persistent component, by class name. Sorted, so save_state() writes persist.json in alphabetical order.
  std::map<std::string, ops> m_components;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_PERSISTSYSTEM_HPP__
