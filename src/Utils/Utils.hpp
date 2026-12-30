#ifndef SRC_UTILS_UTILS_HPP__
#define SRC_UTILS_UTILS_HPP__


#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <entt/entity/fwd.hpp>
#include <functional>
#include <optional>
#include <string>

// Forward declarations
namespace sf
{
class RenderWindow;
class View;
} // namespace sf

namespace Game::Cmp
{
class Position;
class RectBounds;
class PlayerHealth;
class ZOrderValue;
class System;
class LerpPosition;
class CurrentScene;
} // namespace Game::Cmp

namespace Game::PathFinding
{
class SpatialHashGrid;
} // namespace Game::PathFinding

namespace Game::Cmp::Crypt
{
struct FloodMap;
} // namespace Game::Cmp::Crypt

namespace Game::Cmp::SceneSettings
{
enum class SceneId;
} // namespace Game::Cmp::SceneSettings

namespace Game::Cmp::Player
{
class Wealth;
class Mortality;
class LastGraveyardPosition;
class RuinLocation;
} // namespace Game::Cmp::Player

namespace Game::Utils
{

//! @brief How a coordinate should be rounded when snapping to the grid.
enum class Rounding {
  //! @brief Truncate towards zero (std::trunc).
  TOWARDS_ZERO,
  //! @brief Round away from zero (ceil for positive values, floor for negative values).
  AWAY_ZERO,
  //! @brief Round to the nearest grid line (std::round).
  NEAREST
};

// Pure utility functions - no registry needed

//! @brief Check whether a rectangle at `position` with size `size` lies fully within a map of `map_grid_size` grid cells.
//! @param position The top-left position of the rectangle to test, in pixels.
//! @param size The size of the rectangle to test, in pixels.
//! @param map_grid_size The size of the map, in grid cells.
//! @return bool true if the rectangle is fully within [0, map_width) x [0, map_height).
bool is_in_bounds( const sf::Vector2f &position, const sf::Vector2f &size, const sf::Vector2u &map_grid_size );

//! @brief Snap a rectangle's position to the nearest grid cell, preserving its size.
//! @param position The rectangle to snap. Only its position is considered; the size is unchanged.
//! @param rounding How to round the position to the grid.
//! @return sf::FloatRect A new rectangle with the snapped position and the original size.
sf::FloatRect snap_to_grid( const sf::FloatRect &position, Rounding rounding = Rounding::NEAREST ) noexcept;

//! @brief Snap a 2D position to the nearest grid cell.
//! @param position The position to snap.
//! @param rounding How to round the position to the grid.
//! @return sf::Vector2f The snapped position.
sf::Vector2f snap_to_grid( const sf::Vector2f &position, Rounding rounding = Rounding::NEAREST ) noexcept;

//! @brief Snap a Cmp::Position's position to the nearest grid cell, preserving its size.
//! @param position The position component to snap. Only its position is considered; the size is unchanged.
//! @param rounding How to round the position to the grid.
//! @return sf::FloatRect A new rectangle with the snapped position and the original size.
sf::FloatRect snap_to_grid( const Cmp::Position &position, Rounding rounding ) noexcept;

//! @brief Get the mouse cursor's world-space bounds within the given game view.
//! @param window The render window the mouse position is read from.
//! @param gameview The view used to map the mouse's pixel position into world coordinates.
//! @return sf::FloatRect A small (2x2 px) bounds centered on the mouse's world position.
sf::FloatRect get_mouse_bounds_in_gameview( const sf::RenderWindow &window, const sf::View &gameview );

//! @brief Removes all Cmp::SelectedPosition components
//! @param reg
void reset_all_selected_positions( entt::registry &reg );

//! @brief Find the entity whose Cmp::Position intersects `match`.
//! @param reg reference to the entt registry
//! @param match The position to test for intersection.
//! @return entt::entity The first matching entity, or entt::null if none intersects.
entt::entity get_world_pos_entt( entt::registry &reg, Cmp::Position match );

//! @brief True if the plant has a Cmp::Health and it has been drained to zero (weapon hits, foraging, decay or kills).
//! @note Depleted plants are removed from the world (see PlantSystem::player_plant_interact).
//! @param reg reference to the entt registry
//! @param plant_entt The plant multiblock entity.
//! @return bool True if the plant's Cmp::Health is at or below zero.
bool is_plant_depleted( entt::registry &reg, entt::entity plant_entt );

//! @brief Find a random cell in the nearest ring of grid cells around `source` that has a free cell,
//! searching outwards one ring at a time.
//! @param source The source's bounds, e.g. a plant's whole footprint. Snapped to the grid.
//! @param max_rings How many rings out from `source` to search.
//! @param is_free Whether a cell (top-left position) is free.
//! @return std::optional<sf::Vector2f> top-left of the cell, or nullopt if no ring has a free cell.
std::optional<sf::Vector2f> find_random_cell_near( const sf::FloatRect &source, int max_rings, const std::function<bool( const sf::Vector2f & )> &is_free );

//! @brief Find the cell nearest the centre of `source` in the nearest ring of grid cells around `source` that has a
//! free cell, searching outwards one ring at a time. Within a ring, edge-adjacent cells come before diagonal ones.
//! @param source The source's bounds, e.g. the player's position. Snapped to the grid for the rings.
//! @param max_rings How many rings out from `source` to search.
//! @param is_free Whether a cell (top-left position) is free.
//! @return std::optional<sf::Vector2f> top-left of the cell, or nullopt if no ring has a free cell.
std::optional<sf::Vector2f> find_nearest_cell_near( const sf::FloatRect &source, int max_rings, const std::function<bool( const sf::Vector2f & )> &is_free );

//! @brief Spatial grids used by is_free_spawn_area() instead of scanning the registry.
struct SpawnGrids
{
  //! @brief NPC navmesh: a non-empty bucket is a walkable world tile, i.e. not blocked by a Cmp::Npc::NoPathFinding
  //! entity (obstacle, plant, building). Also holds the NPCs that pathfind on it. Required.
  const PathFinding::SpatialHashGrid *navmesh = nullptr;
  //! @brief Ghost navmesh, checked for ghost NPCs only. Optional.
  const PathFinding::SpatialHashGrid *ghost_navmesh = nullptr;
  //! @brief Loot drops (Cmp::Loot). Optional.
  const PathFinding::SpatialHashGrid *loot_sm = nullptr;
  //! @brief Static structures (see Scene::m_reserved_sm). Optional.
  const PathFinding::SpatialHashGrid *reserved_sm = nullptr;
  //! @brief Ground world items (see Scene::m_item_sm), including ones dropped after the navmesh was built. Optional.
  const PathFinding::SpatialHashGrid *item_sm = nullptr;
};

//! @brief Whether something can be spawned/dropped on `area`: every grid cell under it is a walkable, unreserved world
//! tile, and it is free of loot, world items, NPCs and the player.
//! @param reg reference to the entt registry
//! @param area World-space rect, e.g. an NPC footprint or a single grid cell.
//! @param grids The spatial grids to look up. Nothing is free without `grids.navmesh`.
//! @return bool true if `area` is free.
bool is_free_spawn_area( entt::registry &reg, const sf::FloatRect &area, const SpawnGrids &grids );

//! @brief Word-wraps text to fit within max_chars_per_line, preserving existing newlines as hard breaks.
//! @note Approximate (assumes roughly-uniform character width) - fine for a fatal-error debug screen.
//! @param text The text to wrap.
//! @param max_chars_per_line The maximum number of characters allowed per line.
//! @return std::string The word-wrapped text.
std::string wrap_text_to_width( const std::string &text, std::size_t max_chars_per_line );

// Entity/registry utility functions - declarations only

//! @brief Get the pixel position of an entity's Cmp::Position component.
//! @param registry reference to the entt registry
//! @param entity The entity to get the pixel position for.
//! @return std::optional<sf::Vector2f> The entity's position, or std::nullopt if it has no Cmp::Position.
std::optional<sf::Vector2f> get_pixel_position( entt::registry &registry, entt::entity entity );

//! @brief Where an entity's sprite is drawn: `pos` moved by the entity's Cmp::AbsoluteRenderOffset, if it has one (e.g.
//!        an obstacle cap, drawn a cell above its Position, or the flying player).
//! @param registry reference to the entt registry
//! @param entity The entity.
//! @param pos The entity's Cmp::Position.
//! @return sf::FloatRect The drawn bounds.
[[nodiscard]] sf::FloatRect get_drawn_bounds( const entt::registry &registry, entt::entity entity, const sf::FloatRect &pos );

//! @brief Get the scene setting cmp object
//! @tparam SCENESETTING The scene setting component type to retrieve.
//! @param reg reference to the entt registry
//! @return SCENESETTING& Reference to the singleton scene setting component.
//! @throws std::runtime_error if no entity has a SCENESETTING component.
template <typename SCENESETTING>
SCENESETTING &scene_setting( entt::registry &reg )
{
  entt::entity scene_entt = entt::null;
  SCENESETTING *scene_setting_cmp = nullptr;
  auto scene_setting_view = reg.view<SCENESETTING>();
  if ( scene_setting_view->empty() ) { throw std::runtime_error( "Unable to get scene setting component!" ); }
  scene_entt = scene_setting_view.front();
  if ( scene_entt == entt::null ) { throw std::runtime_error( "Unable to get entity for scene setting component!" ); }
  scene_setting_cmp = reg.try_get<SCENESETTING>( scene_entt );
  return *scene_setting_cmp;
}

//! @brief Check which scene owns the registry.
//! @param reg reference to the entt registry
//! @param scene_id The scene to test for.
//! @return bool true if the registry's Cmp::SceneSettings::CurrentScene matches `scene_id`. False if it has none (e.g. menu scenes).
bool is_current_scene( entt::registry &reg, Cmp::SceneSettings::SceneId scene_id );

//! @brief Movement speed multiplier from burrs stuck to `entt`, and burrs stuck to the faces of obstacles neighbouring `pos`
//! (each face slows the grid position outside it).
//! @param reg reference to the entt registry
//! @param entt The moving entity (player or NPC); its own Cmp::BurrCount, if any, is included.
//! @param pos The moving entity's current position.
//! @return float Compounded multiplier in (0, 1], see Cmp::Persist::BurrSlowFactor. 1.f if there are no burrs.
float get_burr_speed_multiplier( entt::registry &reg, entt::entity entt, const Cmp::Position &pos );

//! @brief Movement speed multiplier from walking through grass (Cmp::Plant::Grass) at `pos`.
//! @param reg reference to the entt registry
//! @param pos The moving entity's current position. A centred half-size hitbox is used, so neighbouring cells don't count.
//! @return float Cmp::Persist::GrassSlowFactor if `pos` is in grass, else 1.f. Grass doesn't stack. Also 1.f while
//! the factor is zero: grass then blocks the player instead of slowing (see is_blocked_by_grass()).
float get_grass_speed_multiplier( entt::registry &reg, const Cmp::Position &pos );

//! @brief The flooded crypt's water depths (see Sys::Crypt::FloodedCryptVariant), if this registry has any.
//! @param reg reference to the entt registry
//! @return The Cmp::Crypt::FloodMap, or nullptr when the scene is not flooded.
[[nodiscard]] const Cmp::Crypt::FloodMap *get_flood_map( entt::registry &reg );

//! @brief Where an entity's feet touch the water: the bottom-centre of its position, one pixel inside it.
//! @param rect The entity's position/bounds.
//! @return World position, in pixels.
[[nodiscard]] sf::Vector2f flood_foot_position( const sf::FloatRect &rect );

//! @brief Movement speed multiplier from wading through deep flood water (Cmp::Crypt::FloodDepth::HIGH) at `pos`.
//! @param reg reference to the entt registry
//! @param pos The moving entity's current position; the depth is taken under its feet, see flood_foot_position().
//! @return float Cmp::Persist::CryptFloodDeepSlowFactor in deep water, else 1.f (also when the scene is not flooded).
float get_flood_speed_multiplier( entt::registry &reg, const Cmp::Position &pos );

//! @brief Whether `pos` is in grass (Cmp::Plant::Grass).
//! @param reg reference to the entt registry
//! @param pos The entity's position. A centred half-size hitbox is used, so neighbouring cells don't count.
//! @return true if `pos` is in grass.
bool is_in_grass( entt::registry &reg, const Cmp::Position &pos );

//! @brief Whether a move from `from` to `to` enters grass (Cmp::Plant::Grass): `to` overlaps grass that `from` doesn't.
//! @param reg reference to the entt registry
//! @param from The mover's current bounds.
//! @param to The mover's target bounds.
//! @return true if the move enters grass.
bool enters_grass( entt::registry &reg, const sf::FloatRect &from, const sf::FloatRect &to );

//! @brief Whether grass (Cmp::Plant::Grass) blocks a move from `from` to `to`. Grass only blocks while
//! Cmp::Persist::GrassSlowFactor is zero, and only a move into grass that `from` isn't already in, so an
//! entity caught in grass (e.g. when the setting changes) can still walk out of it.
//! @param reg reference to the entt registry
//! @param from The mover's current collision bounds.
//! @param to The mover's target collision bounds.
//! @return true if the move is blocked by grass.
bool is_blocked_by_grass( entt::registry &reg, const sf::FloatRect &from, const sf::FloatRect &to );

//! @brief Get the Grid Position object
//! @tparam Signedness The signedness of the grid position coordinates (int or unsigned int).
//! @param registry reference to the entt registry
//! @param entity The entity to get the grid position for.
//! @return std::optional<sf::Vector2<Signedness>> The entity's position converted to grid coordinates,
//! or std::nullopt if it has no Cmp::Position.
template <typename Signedness>
std::optional<sf::Vector2<Signedness>> get_grid_position( entt::registry &registry, entt::entity entity );

extern template std::optional<sf::Vector2<int>> get_grid_position( entt::registry &, entt::entity );
extern template std::optional<sf::Vector2<unsigned int>> get_grid_position( entt::registry &, entt::entity );

} // namespace Game::Utils

#endif // SRC_UTILS_UTILS_HPP__
