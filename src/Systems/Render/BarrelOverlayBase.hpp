#ifndef SRC_SYSTEMS_RENDER_BARRELOVERLAYBASE_HPP__
#define SRC_SYSTEMS_RENDER_BARRELOVERLAYBASE_HPP__

#include <Components/Cart/Barrel.hpp>
#include <Systems/Render/BaseOverlaySystem.hpp>
#include <Systems/Render/UiLayout.hpp>
#include <Systems/Stores/StoreKey.hpp>

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <iterator>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace Game::Sys
{

//! @brief Shared drawing for the overlays that show the cart's barrels: a row of res/ui/barrel_slot.json slots, one per
//! Cmp::Cart::Barrel, inside a res/ui/barrel_panel.json panel. Each slot draws its part outlines and the part sprites of
//! its filled flags. Used by CartOverlaySystem (in the graveyard) and LevelCompleteOverlaySystem (the tally).
//!
//! The panel is authored around one slot; the padding between the two is kept around the whole row, and around any
//! other content drawn with draw_panel(). Everything here must be called inside an ImGui window.
class BarrelOverlayBase : public BaseOverlaySystem
{
public:
  //! @brief How far the level complete tally has got through a barrel row. Everything before the current position is
  //! counted (dimmed); the current position is highlighted.
  struct BarrelProgress
  {
    //! @brief The barrel being counted. Barrels before it are counted; barrels.size() means every barrel is counted.
    std::size_t barrel{ 0 };
    //! @brief Slot position in Cmp::Cart::Barrel of the part being counted. Earlier parts are counted.
    std::size_t slot{ 0 };
    //! @brief The full-barrel bonus: highlight the whole slot. Every part of the barrel is counted, `part` is ignored.
    bool whole_barrel{ false };
  };

  //! @brief Highlight colour of the element being counted (barrels, preserved jars).
  static constexpr sf::Color kTallyHighlight{ 255, 215, 80 };

protected:
  //! @brief Load the slot and panel layouts.
  //! @throws std::runtime_error if res/ui/barrel_slot.json lacks an outline or an icon for each Cmp::Cart::Barrel slot
  //! sprite (icons are named by their part's sprite), or res/ui/barrel_panel.json does not hold
  //! exactly one ui_outline (it is used whatever its name).
  BarrelOverlayBase( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Padding kept between the panel's border and its content.
  //! @param scale UI scale.
  [[nodiscard]] sf::Vector2f panel_padding( float scale ) const;

  //! @brief Window pixel size of the panel draw_barrel_row() draws round `barrel_count` slots.
  //! @param barrel_count Number of barrels in the row.
  //! @param scale UI scale.
  [[nodiscard]] sf::Vector2f barrel_row_size( std::size_t barrel_count, float scale ) const;

  //! @brief Draw the panel and a row of barrel slots, with the filled part sprites.
  //! @param barrels The barrels, left to right.
  //! @param top_left Window pixel position of the panel's top-left.
  //! @param scale UI scale.
  //! @param progress Tally position to dim/highlight, or std::nullopt for neither.
  void draw_barrel_row( std::span<const Cmp::Cart::Barrel> barrels, sf::Vector2f top_left, float scale, std::optional<BarrelProgress> progress );

  //! @brief Draw the res/ui/barrel_panel.json panel, moved and resized to `rect`.
  //! @param rect Window pixel rectangle of the panel.
  //! @param scale UI scale, for the border thickness.
  void draw_panel( const sf::FloatRect &rect, float scale );

  //! @brief The style of a barrel slot's empty part outline, for other empty slots drawn to match.
  [[nodiscard]] const Render::UiLayout::Outline &empty_slot_style() const { return m_slot_layout->m_outlines.front(); }

  //! @brief Dim an already counted element of the tally.
  //! @param rect Window pixel rectangle to dim.
  static void dim_rect( const sf::FloatRect &rect );

  //! @brief Highlight the element of the tally being counted.
  //! @param rect Window pixel rectangle to highlight.
  //! @param scale UI scale, for the border thickness.
  //! @param colour Highlight colour; its alpha is ignored.
  static void highlight_rect( const sf::FloatRect &rect, float scale, sf::Color colour = kTallyHighlight );

  //! @brief Window pixel size of a sprite drawn by render_icon() at `scale`. A missing sprite measures as one grid cell,
  //! the size of the fallback square render_icon() draws for it.
  //! @param sprite The sprite.
  //! @param scale Sprite scale.
  [[nodiscard]] static sf::Vector2f sprite_size( const Sys::SpriteKey &sprite, float scale );

  //! @brief Index of the layout element named `name`, for looking it up once rather than by name every frame.
  //! @param elements A UiLayout element list, e.g. m_icons.
  //! @param name The element's name.
  //! @param kind The element's kind, for the error, e.g. "ui_icon".
  //! @param file The layout file, for the error.
  //! @throws std::runtime_error if there is none, naming it and the layout file.
  template <typename Element>
  [[nodiscard]] static std::size_t find_element_index( const std::vector<Element> &elements, std::string_view name, std::string_view kind,
                                                       std::string_view file )
  {
    const auto it = std::ranges::find( elements, name, &Element::name );
    if ( it == elements.end() ) { throw std::runtime_error( std::format( "Missing '{}' {} in {}", name, kind, file ) ); }
    return static_cast<std::size_t>( std::distance( elements.begin(), it ) );
  }

  //! @brief Border width, before UI scaling, of highlighted elements and empty slots.
  static constexpr float kLineWidth = 3.f;

private:
  //! @brief Draw one barrel slot with its filled part sprites.
  //! @param barrel The barrel.
  //! @param barrel_idx The barrel's index in the row, compared with `progress`.
  //! @param slot_origin Window pixel position of the slot's top-left.
  //! @param scale UI scale.
  //! @param progress Tally position to dim/highlight, or std::nullopt for neither.
  void draw_barrel_slot( const Cmp::Cart::Barrel &barrel, std::size_t barrel_idx, sf::Vector2f slot_origin, float scale,
                         std::optional<BarrelProgress> progress );

  //! @brief Alpha of the black wash dim_rect() draws over counted elements.
  static constexpr std::uint8_t kDimAlpha = 140;

  //! @brief Alpha of the fill highlight_rect() draws over the element being counted.
  static constexpr std::uint8_t kHighlightFillAlpha = 70;

  //! @brief The layout of one barrel slot, moved to each slot's position as it is drawn.
  std::unique_ptr<Render::UiLayout> m_slot_layout;

  //! @brief The border and background behind the content, authored around one slot. Its single ui_outline is
  //! resized to fit the content.
  std::unique_ptr<Render::UiLayout> m_panel_layout;

  //! @brief For each Cmp::Cart::Barrel slot, the index of its icon in m_slot_layout->m_icons.
  std::array<std::size_t, Cmp::Cart::Barrel::size()> m_part_icon_idx{};
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_RENDER_BARRELOVERLAYBASE_HPP__
