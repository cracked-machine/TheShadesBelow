#ifndef SRC_SYSTEMS_RENDER_VISIBILITYMASKRENDERSYSTEM_HPP__
#define SRC_SYSTEMS_RENDER_VISIBILITYMASKRENDERSYSTEM_HPP__

#include <PathFinding/SmartPointers.hpp>
#include <Systems/Render/RenderSystem.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <entt/entity/fwd.hpp>

#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <vector>

// clang-format off
namespace sf { class VertexArray; }
namespace Game::Cmp::Village { class Building; struct VisibilityMask; }
namespace Game::Cmp::University { struct VisibilityMask; }
// clang-format on

namespace Game::Sys
{

class Store;

//! @brief Builds and draws the visibility masks: Cmp::Village::VisibilityMask (black cells hiding village building
//! interiors while the player is outside, and everything else while they are inside) and Cmp::University::VisibilityMask
//! (black cells hiding every university structure the player is not in).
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

  //! @brief Choose the building/rooms the player is in, advance the fades and rebuild the visible cells of each mask.
  //! Call after RenderGameSystem::update_camera() and before RenderGameSystem::render_game().
  //! @param dt
  void update( sf::Time dt );

  //! @brief Draw the mask, then redraw whatever part of the player it must not hide.
  //! @param mask_cmp
  void draw( const Cmp::Village::VisibilityMask &mask_cmp );

  //! @brief Draw the university mask. A player flying over it is redrawn on top.
  //! @param mask_cmp
  void draw( const Cmp::University::VisibilityMask &mask_cmp );

  //! @brief Set the university building grid (see Sys::ProcGen::UniversityBuildingGenerator::init()) the university mask
  //! is built from. Kept as a weak pointer: the scene owns it.
  void set_building_grid( const PathFinding::SpatialHashGridSharedPtr &building_sm );

private:
  //! @brief Find the building the player is in, and store it in the mask. The mask keeps its last building if there is none.
  //! @return true if the player is inside a building
  bool find_player_building( Cmp::Village::VisibilityMask &mask_cmp );

  //! @brief Step the mask's fade towards the inside or outside mask.
  static void update_fade( Cmp::Village::VisibilityMask &mask_cmp, bool inside, sf::Time dt );

  //! @brief Fade each university room in while the player's bounds overlap it, and out otherwise; the corridors and
  //! antechambers fade as one (see Utils::University::fades_together()), and also stay in while the player stands
  //! squarely in a doorway. Then rebuild the mask's vertices over the structures' cells (only the strip above a wall cap
  //! in a capped cell). With Cmp::Persist::UniversityMaskHidesWalls, also mask walls, caps and doorways as much as the
  //! most visible structure they border, except the scene's own walls (the map's outer wall). No-op without a building
  //! grid, see set_building_grid().
  void update_university_mask( Cmp::University::VisibilityMask &mask_cmp, sf::Time dt );

  //! @brief Set m_view_cells from the world view: the cells in view, padded by one.
  void set_view_cells();

  //! @brief The masked part of a cell, in pixels down from its top edge; empty when bottom <= top.
  struct Span
  {
    //! @brief Top of the masked part.
    float top{ 0.f };
    //! @brief Bottom of the masked part.
    float bottom{ 0.f };
  };

  //! @brief Set m_view_cells, and reset both span buffers to match.
  void reset_spans();

  //! @brief Mask every building interior, down to the top of the south wall's caps in its bottom row. With
  //! Cmp::Persist::VillageMaskHidesWalls, mask the whole wall ring and the north wall's caps instead.
  void fill_outside_spans();

  //! @brief Mask everything but the mask's building, down to the top of the north wall's caps.
  void fill_inside_spans( const Cmp::Village::VisibilityMask &mask_cmp );

  //! @brief Set the masked span of every visible cell in `cells`.
  void set_cells( std::vector<Span> &spans, const sf::IntRect &cells, Span span ) const;

  //! @brief Set the masked span of each of the building's cap cells in `cells`. Caps of destroyed walls are gone, so
  //! their cells are left alone.
  void set_cap_gaps( std::vector<Span> &spans, const Cmp::Village::Building &building_cmp, const sf::IntRect &cells, Span span );

  //! @brief Rebuild the mask's vertices from the span buffers and its fade, raising each masked area's top edge by a
  //! cap's height to line up with the walls.
  void rebuild_vertices( Cmp::Village::VisibilityMask &mask_cmp );

  //! @brief Append a black quad, unless it is empty or fully transparent.
  static void add_quad( sf::VertexArray &vertices, sf::Vector2f top_left, sf::Vector2f bottom_right, float alpha );

  //! @brief Raise a cell's top edge: append a strip of the given height above it when the cell is more masked than the
  //! bottom of the cell above, blended over that cell so the strip ends up at the cell's alpha.
  static void add_top_extension( sf::VertexArray &vertices, sf::Vector2f cell_px, float right, float height, float alpha, float above_alpha );

  //! @brief Redraw, over the mask, the part of the player outside the building they are in or leaving, so the inside
  //! mask doesn't clip them in a doorway.
  void draw_player_outside_building( const Cmp::Village::VisibilityMask &mask_cmp );

  //! @brief With Cmp::Persist::VillageMaskHidesWalls, redraw over the outside mask the part of the player overlapping a
  //! building's footprint, so its masked walls and caps don't clip them.
  void draw_player_over_hidden_walls( const Cmp::Village::VisibilityMask &mask_cmp );

  //! @brief The mask's building, or nullptr if it has none or it no longer exists.
  [[nodiscard]] const Cmp::Village::Building *find_building( const Cmp::Village::VisibilityMask &mask_cmp ) const;

  //! @brief Index into the height buffers of a cell inside m_view_cells.
  [[nodiscard]] std::size_t cell_index( sf::Vector2i cell ) const;

  //! @brief A world position as a fraction of the view, clamped to 0..1.
  [[nodiscard]] static sf::Vector2f view_fraction( const sf::FloatRect &view_bounds, sf::Vector2f world_px );

  //! @brief Height in pixels of the transparent strip at the top of the current scene's wall cap sprite (the university's
  //! in the university scene, otherwise the village's), read from its texture on first use.
  float cap_gap();

  //! @brief The system store, to look up RenderGameSystem.
  Store &m_sys;

  //! @brief The scene-owned university building grid, see set_building_grid().
  PathFinding::SpatialHashGridWeakPtr m_building_sm;

  //! @brief The cells in view, padded by one. Set by reset_spans().
  sf::IntRect m_view_cells;

  //! @brief The masked span of each cell in m_view_cells while outside: none, the whole cell, the transparent strip
  //! above a wall cap's pixels, or (hiding walls) only the cap's pixels.
  std::vector<Span> m_outside_spans;

  //! @brief As m_outside_spans, while inside.
  std::vector<Span> m_inside_spans;

  //! @brief Cached results of cap_gap(), by cap sprite name
  std::map<std::string, float, std::less<>> m_cap_gaps;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_RENDER_VISIBILITYMASKRENDERSYSTEM_HPP__
