#ifndef SRC_SYSTEMS_RENDER_LEVELCOMPLETEOVERLAYSYSTEM_HPP__
#define SRC_SYSTEMS_RENDER_LEVELCOMPLETEOVERLAYSYSTEM_HPP__

#include <Components/Cart/Barrel.hpp>
#include <Systems/Render/BarrelOverlayBase.hpp>
#include <Systems/Render/UiLayout.hpp>
#include <Systems/Stores/StoreKey.hpp>

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Time.hpp>

#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <string_view>

namespace Game::Sys
{

//! @brief Draws the level complete screen of Scene::LevelCompleteScene, laid out by res/ui/levelcomplete.json: the title,
//! the continue prompt, the tally table, the player's wealth, the item on the table, a "Barrels" section with the barrel
//! row and an "Inventory" section of icon rows, highlighting each element as it is scored.
class LevelCompleteOverlaySystem : public BarrelOverlayBase
{
public:
  //! @brief Highlight colour of a spare cadaver part being counted, setting it apart from the barrelled parts.
  static constexpr sf::Color kSpareHighlight{ 255, 110, 60 };

  //! @brief How far the tally has got through a row of icons (e.g. preserved jars).
  struct IconProgress
  {
    //! @brief The icon being counted. Icons before it are counted; the icon count means every icon is counted.
    std::size_t current{ 0 };
  };

  //! @brief One sprite frame drawn as an icon.
  struct Icon
  {
    //! @brief The sprite.
    Sys::SpriteKey sprite;
    //! @brief The frame of `sprite` to draw.
    std::size_t sprite_index{ 0 };
  };

  //! @brief One row of icons in the inventory section.
  struct IconRow
  {
    //! @brief The icons, left to right.
    std::span<const Icon> icons;
    //! @brief Tally position in the row, or std::nullopt before counting reaches it.
    std::optional<IconProgress> progress;
    //! @brief Colour of the highlight on the icon being counted.
    sf::Color highlight{ kTallyHighlight };
  };

  //! @brief What the tally has counted so far. The keys of the res/ui/levelcomplete.json "tally_table" rows name these
  //! fields, see tally_value().
  struct TallyCounts
  {
    //! @brief Cadaver parts counted.
    int barrel_parts{ 0 };
    //! @brief Full barrels counted.
    int full_barrels{ 0 };
    //! @brief Preserved jars counted.
    int inventory_jars{ 0 };
    //! @brief Spare cadaver parts (in the inventory, not a barrel) counted.
    int inventory_parts{ 0 };
  };

  //! @brief The res/ui/levelcomplete.json "tally_table" row keys, one per TallyCounts field (see tally_value()).
  //! @{
  static constexpr std::string_view kPartsRow = "parts";
  static constexpr std::string_view kFullBarrelsRow = "full_barrels";
  static constexpr std::string_view kJarsRow = "jars";
  static constexpr std::string_view kSparePartsRow = "spare_parts";
  //! @}

  //! @brief A tally table row (caption and value) pulsing as its entry is counted.
  struct TallyPulse
  {
    //! @brief Key of the row being counted, e.g. kPartsRow.
    std::string_view row;
    //! @brief Colour of the pulse: the highlight colour of the element being counted.
    sf::Color colour{ kTallyHighlight };
    //! @brief How far the row is tinted toward `colour`: 1 is full colour, 0 is plain white.
    float strength{ 0.f };
  };

  //! @brief Everything the screen shows this frame.
  struct Screen
  {
    //! @brief The barrels, left to right. The "Barrels" section is left out when there are none.
    std::span<const Cmp::Cart::Barrel> barrels;
    //! @brief Tally position in the barrel row, or std::nullopt before counting starts.
    std::optional<BarrelProgress> barrel_progress;
    //! @brief The inventory rows, top to bottom. Empty rows are skipped; when every row is empty, the player's empty
    //! inventory slots are shown instead.
    std::span<const IconRow> icon_rows;
    //! @brief What the tally has counted so far.
    TallyCounts counts;
    //! @brief The row pulsing as its entry is counted, or std::nullopt for none.
    std::optional<TallyPulse> tally_pulse;
    //! @brief The item on the table, or std::nullopt for an empty table.
    std::optional<Icon> table_item;
    //! @brief Highlight colour of `table_item`.
    sf::Color table_highlight{ kTallyHighlight };
    //! @brief Whether to draw the continue prompt this frame (the caller flashes it once everything is counted).
    bool show_continue{ false };
  };

  //! @brief Construct a new Level Complete Overlay System object. Loads res/ui/levelcomplete.json.
  //! @throws std::runtime_error if the layout is missing an element, or has a "tally_table" row key that is not a
  //! TallyCounts field.
  //! @param reg
  //! @param window
  //! @param sound_bank
  LevelCompleteOverlaySystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Unused: the level complete scene has no OverlayArbitrationSystem frame, so it calls render() instead.
  void update( [[maybe_unused]] sf::Time dt ) override {}

  //! @brief Draw the screen in its own ImGui frame. Call after the SFML parts of the scene are drawn, as the ImGui frame is
  //! rendered over them.
  //! @param dt
  //! @param screen What to show.
  void render( sf::Time dt, const Screen &screen );

private:
  //! @brief Draw the title and continue prompt labels.
  //! @param show_continue Whether to draw the continue prompt this frame.
  void render_labels( bool show_continue );

  //! @brief Draw the player's wealth at the "wealth_txt" label as a caption/value row, spaced like the tally table.
  void render_wealth();

  //! @brief Draw the "tally_table": one row per layout row, its caption then its TallyCounts value.
  //! @param counts What the tally has counted so far.
  //! @param pulse The row pulsing as its entry is counted, or std::nullopt.
  void render_tally_table( const TallyCounts &counts, const std::optional<TallyPulse> &pulse );

  //! @brief Draw the item on the table fitted and centred in the "table_icon" rect, highlighted.
  //! @param item The item.
  //! @param highlight Highlight colour.
  void render_table_item( const Icon &item, sf::Color highlight );

  //! @brief Draw the inventory rows of icons inside a barrel-style panel, rows left-aligned.
  //! @param icon_rows The rows, top to bottom. Empty rows are skipped.
  //! @param top_left Window pixel position of the panel's top-left.
  //! @param scale UI scale.
  void render_icon_rows( std::span<const IconRow> icon_rows, sf::Vector2f top_left, float scale );

  //! @brief Draw a row of `slot_count` empty slots inside a barrel-style panel, for when the inventory holds nothing to
  //! count.
  //! @param slot_count Number of empty slots, e.g. the player's inventory slot count.
  //! @param top_left Window pixel position of the panel's top-left.
  //! @param scale UI scale.
  void render_empty_slots( std::size_t slot_count, sf::Vector2f top_left, float scale );

  //! @brief Draw a section caption, left-aligned above a section.
  //! @param caption The caption text.
  //! @param top_left Window pixel position of the caption's top-left.
  //! @param scale UI scale, for the font size.
  //! @return The caption's height plus the gap beneath it, in window pixels.
  static float render_caption( std::string_view caption, sf::Vector2f top_left, float scale );

  //! @brief The TallyCounts field named by a "tally_table" row key.
  //! @param counts The counts.
  //! @param key The row key, e.g. "parts".
  //! @return The field's value, or std::nullopt if `key` names no field.
  [[nodiscard]] static std::optional<int> tally_value( const TallyCounts &counts, std::string_view key );

  //! @brief The screen's layout (res/ui/levelcomplete.json), synced to the window each frame.
  std::unique_ptr<Render::UiLayout> m_layout;

  //! @brief Indices of the layout's elements, resolved (and checked) in the constructor.
  //! @{
  std::size_t m_title_idx{ 0 };       //!< m_labels "title_lbl"
  std::size_t m_continue_idx{ 0 };    //!< m_labels "continue_txt"
  std::size_t m_wealth_idx{ 0 };      //!< m_labels "wealth_txt": top-left of the wealth row
  std::size_t m_table_item_idx{ 0 };  //!< m_icons "table_icon"
  std::size_t m_barrels_idx{ 0 };     //!< m_icons "cart_icon": top-left of the "Barrels" section
  std::size_t m_inventory_idx{ 0 };   //!< m_icons "inventory_icon": top-left of the "Inventory" section
  std::size_t m_tally_table_idx{ 0 }; //!< m_tables "tally_table"
  //! @}

  //! @brief Sprite scale of the inventory icons, before UI scaling.
  static constexpr float kInventoryIconScale = 2.f;
  //! @brief Gap between icons in a row, as a fraction of the icon width.
  static constexpr float kIconGapFraction = 0.25f;
  //! @brief Gap between inventory rows, before UI scaling.
  static constexpr float kRowGap = 20.f;
  //! @brief Section caption font size, before UI scaling.
  static constexpr float kCaptionFontSize = 32.f;
  //! @brief Gap under a section caption, before UI scaling.
  static constexpr float kCaptionGap = 10.f;
  //! @brief Horizontal cell padding of the tally table and wealth row, so their columns are spaced apart, before UI
  //! scaling.
  static constexpr float kTallyColumnPadding = 12.f;
  //! @brief Outline width of the screen text, before UI scaling.
  static constexpr float kTextOutline = 2.f;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_RENDER_LEVELCOMPLETEOVERLAYSYSTEM_HPP__
