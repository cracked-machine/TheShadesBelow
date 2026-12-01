#ifndef SRC_SYSTEMS_RENDER_VISIBILITYMASKRENDERSYSTEM_HPP__
#define SRC_SYSTEMS_RENDER_VISIBILITYMASKRENDERSYSTEM_HPP__

#include <Systems/Render/RenderSystem.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <entt/entity/fwd.hpp>

#include <cstddef>
#include <optional>
#include <vector>

// clang-format off
namespace sf { class Image; class VertexArray; }
namespace Game::Cmp::Village { class Building; struct VisibilityMask; }
// clang-format on

namespace Game::Sys
{

class Store;

//! @brief Builds and draws Cmp::Village::VisibilityMask: black cells hiding village building interiors while the player is
//! outside, and everything else while they are inside.
//! @details The mask entity is sorted by the z-order queue like any other. RenderGameSystem calls draw() when it reaches it.
class VisibilityMaskRenderSystem : public RenderSystem
{
public:
  //! @brief Construct a new Visibility Mask Render System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  //! @param sys The system store, to look up RenderGameSystem.
  VisibilityMaskRenderSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank, Store &sys );

  //! @brief Choose the building the player is in, advance the fade and rebuild the visible cells of each mask.
  //! Call after RenderGameSystem::update_camera() and before RenderGameSystem::render_game().
  //! @param dt
  void update( sf::Time dt );

  //! @brief Draw the mask, then redraw whatever part of the player it must not hide.
  //! @param mask_cmp
  void draw( const Cmp::Village::VisibilityMask &mask_cmp );

private:
  //! @brief Find the building the player is in, and store it in the mask. The mask keeps its last building if there is none.
  //! @return true if the player is inside a building
  bool find_player_building( Cmp::Village::VisibilityMask &mask_cmp );

  //! @brief Step the mask's fade towards the inside or outside mask.
  static void update_fade( Cmp::Village::VisibilityMask &mask_cmp, bool inside, sf::Time dt );

  //! @brief Set m_view_cells from the world view, and reset both height buffers to match.
  void reset_heights();

  //! @brief Mask every building interior, down to the top of the south wall's caps in its bottom row.
  void fill_outside_heights();

  //! @brief Mask everything but the mask's building, down to the top of the north wall's caps.
  void fill_inside_heights( const Cmp::Village::VisibilityMask &mask_cmp );

  //! @brief Set the masked height of every visible cell in `cells`.
  void set_cells( std::vector<float> &heights, const sf::IntRect &cells, float height ) const;

  //! @brief Mask only the strip above each of the building's caps in `cells`. Caps of destroyed walls are gone, so their
  //! cells are left alone.
  void set_cap_gaps( std::vector<float> &heights, const Cmp::Village::Building &building_cmp, const sf::IntRect &cells );

  //! @brief Rebuild the mask's vertices from the height buffers and its fade.
  void rebuild_vertices( Cmp::Village::VisibilityMask &mask_cmp ) const;

  //! @brief Append a black quad, unless it is empty or fully transparent.
  static void add_quad( sf::VertexArray &vertices, sf::Vector2f top_left, sf::Vector2f bottom_right, float alpha );

  //! @brief Redraw, over the mask, the part of the player outside the building they are in or leaving, so the inside
  //! mask doesn't clip them in a doorway.
  void draw_player_outside_building( const Cmp::Village::VisibilityMask &mask_cmp );

  //! @brief The mask's building, or nullptr if it has none or it no longer exists.
  [[nodiscard]] const Cmp::Village::Building *find_building( const Cmp::Village::VisibilityMask &mask_cmp ) const;

  //! @brief Index into the height buffers of a cell inside m_view_cells.
  [[nodiscard]] std::size_t cell_index( sf::Vector2i cell ) const;

  //! @brief A world position as a fraction of the view, clamped to 0..1.
  [[nodiscard]] static sf::Vector2f view_fraction( const sf::FloatRect &view_bounds, sf::Vector2f world_px );

  //! @brief Height in pixels of the transparent strip at the top of the village wall cap sprite, read from its texture
  //! on first use.
  float cap_gap();

  //! @brief True if row `y` of the one-cell-wide sprite at `origin` has no visible pixel.
  [[nodiscard]] static bool row_is_transparent( const sf::Image &image, sf::Vector2u origin, unsigned int y );

  //! @brief The system store, to look up RenderGameSystem.
  Store &m_sys;

  //! @brief The cells in view, padded by one. Set by reset_heights().
  sf::IntRect m_view_cells;

  //! @brief Pixels of each cell in m_view_cells masked while outside, measured down from its top edge: none, the whole
  //! cell, or (under a wall cap) only the transparent strip above the cap's pixels.
  std::vector<float> m_outside_heights;

  //! @brief As m_outside_heights, while inside.
  std::vector<float> m_inside_heights;

  //! @brief Cached result of cap_gap(); unset until first use
  std::optional<float> m_cap_gap;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_RENDER_VISIBILITYMASKRENDERSYSTEM_HPP__
