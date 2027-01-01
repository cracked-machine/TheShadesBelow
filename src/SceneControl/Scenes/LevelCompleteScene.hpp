#ifndef SRC_SCENECONTROL_SCENES_LEVELCOMPLETESCENE_HPP__
#define SRC_SCENECONTROL_SCENES_LEVELCOMPLETESCENE_HPP__

#include <Components/Cart/Barrel.hpp>
#include <SceneControl/Events/ProcessLevelCompleteSceneInputEvent.hpp>
#include <SceneControl/Scene.hpp>
#include <Systems/Render/LevelCompleteOverlaySystem.hpp>
#include <Systems/Stores/StoreKey.hpp>

#include <SFML/Graphics/Color.hpp>

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

// clang-format off
namespace Game::Sys { class Store; }
namespace Game::Audio { class SoundBank; }
// clang-format on

namespace Game::Scene
{

//! @brief The victory screen shown when the player leaves the graveyard by the horse: the res/scenes/levelcomplete.json
//! room, with the player on the left handing everything over the table to Dr Knox on the right. It scores the cart barrels
//! carried over from the graveyard (+1 per cadaver part, +2 per full barrel), then the inventory: preserved jars (+5 each)
//! and spare cadaver parts not put in a barrel (+1 each), both consumed. One entry per second: each cadaver part and jar
//! is put on the table on its own as it is counted, spare parts one stack per part type at a time; each is highlighted in
//! the cart/inventory panels and its tally row value pulses. The player cannot move. They can only continue once
//! everything has been counted and the last item has left the table. The barrels end with this scene.
//! The screen text, tally table, table item and panels are laid out by res/ui/levelcomplete.json.
class LevelCompleteScene : public Scene<Events::ProcessLevelCompleteSceneInputEvent>
{
public:
  //! @brief Construct a new LevelCompleteScene object
  //! @param sound_bank Shared sound bank used to play/stop audio for this scene
  //! @param system_store Store of game systems the scene drives each update
  //! @param nav_event_dispatcher Used to notify the SceneInputRouter when new input events are available
  LevelCompleteScene( Audio::SoundBank &sound_bank, Sys::Store &system_store, entt::dispatcher &nav_event_dispatcher )
      : Scene( nav_event_dispatcher ),
        m_sound_bank( sound_bank ),
        m_sys( system_store )
  {
  }

  //! @brief Builds the room from res/scenes/levelcomplete.json (walls, floor, table, Dr Knox, night static shader) and
  //! reads its text markers
  void on_init() override;

  //! @brief Reloads persistent state, stops all audio, places the player facing the table, locks the camera on the room
  //! and builds the tally entries from the barrels and inventory
  void on_enter() override;

  //! @brief Destroys the cart barrels, clears the registry, unlocks the camera and stops footstep audio
  void on_exit() override;

  //! @brief Get the name of the scene
  //! @return std::string "LevelCompleteScene"
  [[nodiscard]] std::string get_name() const override { return "LevelCompleteScene"; }

  //! @brief Get the registry object owned by the scene
  //! @return entt::registry&
  entt::registry &registry() override;

protected:
  //! @brief Every second, counts the next tally entry (adding its wealth and playing a loot sound), then renders the room and
  //! the victory screen. The player is held still.
  //! @param dt The time elapsed since the last update
  void do_update( [[maybe_unused]] sf::Time dt ) override;

private:
  //! @brief Shared sound bank used to play/stop audio for this scene
  Audio::SoundBank &m_sound_bank;

  //! @brief Store of game systems the scene drives each update
  Sys::Store &m_sys;

  //! @brief One scored element of the tally.
  struct TallyEntry
  {
    enum class Type {
      //! @brief One cadaver part in a barrel.
      BARREL_PART,
      //! @brief The bonus for a full barrel, after its last part.
      FULL_BARREL,
      //! @brief One preserved jar in the inventory.
      INVENTORY_JAR,
      //! @brief One spare cadaver part in the inventory.
      INVENTORY_PART
    };
    Type type;
    //! @brief PART/FULL_BARREL: index into m_barrels.
    std::size_t barrel{ 0 };
    //! @brief PART: slot position in Cmp::Cart::Barrel.
    std::size_t part{ 0 };
    //! @brief JAR/SPARE_PART: the inventory item, consumed when the entry is counted.
    Sys::ItemKey item{};
    //! @brief JAR/SPARE_PART: the frame of the item's sprite it had in the inventory.
    std::size_t sprite_index{ 0 };
    //! @brief How many items the entry scores: the stack size for INVENTORY_PART, 1 for every other type.
    std::size_t count{ 1 };

    //! @brief JAR/SPARE_PART: the item's icon, its sprite from the item store.
    [[nodiscard]] Sys::LevelCompleteOverlaySystem::Icon icon() const;
  };

  //! @brief Build m_barrels and m_tally_entries from the transferred barrels and the
  //! inventory.
  void build_tally();

  //! @brief How many entries of the given type have been counted so far.
  //! @param type The entry type.
  //! @return The number of entries of that type before m_next_entry.
  [[nodiscard]] int counted( TallyEntry::Type type ) const;

  //! @brief How many items of the given type have been counted so far, a stack counting as its size.
  //! @param type The entry type.
  //! @return The sum of TallyEntry::count over the entries of that type before m_next_entry.
  [[nodiscard]] int counted_items( TallyEntry::Type type ) const;

  //! @brief Whether the tally has finished: every entry is counted and the last item has left the table.
  [[nodiscard]] bool tally_finished() const;

  //! @brief The tally row value pulsing for the entry that has just been counted.
  //! @return The pulse, or std::nullopt before the first entry is counted.
  [[nodiscard]] std::optional<Sys::LevelCompleteOverlaySystem::TallyPulse> tally_pulse() const;

  //! @brief Count m_tally_entries[m_next_entry], adding its wealth to the player.
  void count_next_entry();

  //! @brief Render the victory screen text and the tally rows, highlighting the entry that has just been counted.
  //! @param dt The time elapsed since the last update
  void render( sf::Time dt );

  //! @brief What is on the table: the item of the entry that has just been counted (a barrel's cadaver part, a jar or a spare
  //! part), or nothing for a full-barrel bonus or once the last item has been handed over.
  //! @return The item, or std::nullopt for an empty table, and its highlight colour.
  [[nodiscard]] std::pair<std::optional<Sys::LevelCompleteOverlaySystem::Icon>, sf::Color> table_item() const;

  //! @brief Re-wires the freshly (re)created navmeshes into the systems that depend on them
  void reinit_navmesh();

  //! @brief Hold the player still at the start position, facing the table.
  void hold_player();

  //! @brief The centre of the room, where the camera is held
  sf::Vector2f m_room_centre;

  //! @brief Accumulates elapsed time between tally entries
  sf::Time m_scorecheck_accumulator;

  //! @brief The barrels carried over from the graveyard, left to right
  std::vector<Cmp::Cart::Barrel> m_barrels;

  //! @brief Every scored element, in counting order
  std::vector<TallyEntry> m_tally_entries;

  //! @brief Index of the next entry to count; m_tally_entries.size() once everything is counted
  std::size_t m_next_entry{ 0 };
};

} // namespace Game::Scene

#endif // SRC_SCENECONTROL_SCENES_LEVELCOMPLETESCENE_HPP__
