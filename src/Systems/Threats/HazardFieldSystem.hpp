#ifndef SRC_SYSTEMS_THREATS_HAZARDFIELDSYSTEM_HPP__
#define SRC_SYSTEMS_THREATS_HAZARDFIELDSYSTEM_HPP__

#include <Components/Npc/HazardDamage.hpp>
#include <Components/Player/Mortality.hpp>
#include <Components/Position.hpp>
#include <Components/SceneSettings/CurrentScene.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>
#include <entt/entity/fwd.hpp>

#include <optional>
#include <span>
#include <vector>

// clang-format off
namespace Game::Cmp { class PlayerStats; }
// clang-format on

//! @brief HazardFields are environmental dangers that spread throughout the maze,
//! posing threats to both the player and NPCs. Examples include sinkholes (composed of many
//! Cmp::SinkholeCell) that instantly kill any entity that falls into them, and corruption fields
//! (composed of many Cmp::CorruptionCell) that gradually drain health over time.

namespace Game::Sys
{

template <typename T>
struct HazardTraits;

//! @brief Component requirements for a hazard field cell type: must provide a HazardTraits<T> specialization defining its seed component,
//! field entity tag component, mutually-exclusive hazard type, instant-kill flag, mortality state, sprite type and NPC damage kind.
template <typename T>
concept ValidHazard = requires {
  typename HazardTraits<T>::SeedType;
  typename HazardTraits<T>::FieldType;
  typename HazardTraits<T>::SpreadPeriodType;
  typename HazardTraits<T>::CryptSpreadPeriodType;
  typename HazardTraits<T>::ExcludeHazard;
  { HazardTraits<T>::kills_instantly } -> std::convertible_to<bool>;
  { HazardTraits<T>::mortality_state } -> std::convertible_to<Cmp::Player::Mortality::State>;
  { HazardTraits<T>::sprite_type } -> std::convertible_to<std::string_view>;
  { HazardTraits<T>::spreads_to_open_floor } -> std::convertible_to<bool>;
  { HazardTraits<T>::kHazardKind } -> std::convertible_to<Cmp::Npc::HazardKind>;
};

//! @brief Base that manages the creation and spread of terrain hazard fields (sinkholes, corruption) in a procedural
//! maze. Shared mechanics are defined in HazardFieldSystem.cpp, which also instantiates the base for every hazard type.
//! Behaviour that differs per hazard type lives in hook member functions, explicitly specialised for each HazardType in
//! that hazard's .cpp (SinkHoleHazardSystem.cpp, CorruptionHazardSystem.cpp) and declared in its header:
//! - `bool on_player_contact( entt::entity pc_entt, Cmp::PlayerStats &stats, const Cmp::Position &player_pos,
//!   entt::entity hazard_entt, const Cmp::Position &hazard_pos )` (required): handle the player over one hazard cell;
//!   return true to stop checking further cells this tick. A hazard type that doesn't specialise it fails to compile.
//! - `void before_player_contact_check( entt::entity pc_entt )` (optional): runs before the flying check each tick.
//! - `void on_cell_promoted( entt::entity entity, const Cmp::Position &pos )` (optional): a new hazard cell was added.
//! Optional hooks that aren't specialised do nothing.
//! @tparam HazardType The type of hazard component that this system will manage.
//! Must satisfy the ValidHazard concept.
template <ValidHazard HazardType>
class HazardFieldSystem : public Sys::BaseSystem
{
  //! @brief Convenience alias for the HazardTraits<HazardType> specialization backing this instantiation.
  using Traits = HazardTraits<HazardType>;

public:
  //! @brief Construct a new Hazard Field System object
  //!
  //! @param reg Smart pointer to the entt registry
  //! @param window Reference to the SFML render window
  HazardFieldSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief init the weak pointers for the reserved-positions grid and the NPC navmesh.
  //! @param reserved_sm Positions the field must never spread into.
  //! @param npc_navmesh NPC pathfinding navmesh; cells are removed from it as the field spreads over open floor.
  //! @param world_tile_sm World-tile lookup (see Scene::m_world_tile_sm) used to find spread candidates around each
  //! hazard cell; null falls back to scanning candidate_view().
  //! @param loot_sm Loot drops (Cmp::Loot); any on a cell the field takes over are destroyed.
  //! @param item_sm Ground world items (see Scene::m_item_sm).
  //! @param hazard_sm Sinkhole/corruption cells (see Scene::m_hazard_sm).
  void init( const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &npc_navmesh,
             const PathFinding::SpatialHashGridSharedPtr &world_tile_sm = nullptr,
             const PathFinding::SpatialHashGridSharedPtr &loot_sm = nullptr,
             const PathFinding::SpatialHashGridSharedPtr &item_sm = nullptr,
             const PathFinding::SpatialHashGridSharedPtr &hazard_sm = nullptr )
  {
    m_reserved_sm = reserved_sm;
    m_npc_navmesh = npc_navmesh;
    m_world_tile_sm = world_tile_sm;
    m_loot_sm = loot_sm;
    m_item_sm = item_sm;
    m_hazard_sm = hazard_sm;
  }

  //! @brief Resync with the current scene: reads its Cmp::SceneSettings::CurrentScene (so call this after the scene has
  //! set it), sets the areas the field must never enter, rebuilds the cell index and restarts the spread timer, so
  //! nothing carries over from the previous scene. The systems are shared by every scene, so each scene that uses them
  //! calls this whenever it (re)initialises its spatial maps.
  //! In the crypt the field spreads over open floor only (never crypt walls) at HazardTraits::CryptSpreadPeriodType;
  //! elsewhere it spreads through obstacles and open floor at HazardTraits::SpreadPeriodType.
  //! @param protected_areas Pixel rects the field may not seed or spread into, e.g. the crypt's start and end rooms.
  void configure( std::vector<sf::FloatRect> protected_areas );

  //! @brief Spread the hazard fields, then check for player and NPC collisions with them.
  //! @return The positions of the hazard cells added this frame, at most one per field; empty if none were added.
  std::vector<sf::Vector2f> update( sf::Time dt );

  //! @brief Seed one hazard field per candidate set, unless this hazard type already has field entities (e.g.
  //! re-entering the scene). Each seeded field gets its own entity tagged HazardTraits::FieldType, which its cells point
  //! back to through Cmp::Hazard::FieldCell::field. Each field starts at a random position from its set that has a world
  //! entity, is not a wall, exit or other hazard, and is not reserved. If HazardTraits::SeedType is non-zero the choice
  //! is deterministic.
  //! @param candidate_sets One list of candidate pixel positions per field, e.g. the open tiles of one map quadrant.
  //! @return The positions of the newly seeded hazard cells; empty if fields already existed.
  std::vector<sf::Vector2f> init_hazard_field( std::span<const std::vector<sf::Vector2f>> candidate_sets );

protected:
  //! @brief Hook: handle the player over one hazard cell. Must be specialised per hazard type.
  //! @param pc_entt The player entity.
  //! @param player_stats The player's stats.
  //! @param player_pos The player's bounds.
  //! @param hazard_entt The hazard cell entity.
  //! @param hazard_pos The hazard cell's bounds.
  //! @return true to stop checking further cells this tick.
  bool on_player_contact( entt::entity pc_entt, Cmp::PlayerStats &player_stats, const Cmp::Position &player_pos, entt::entity hazard_entt,
                          const Cmp::Position &hazard_pos );

  //! @brief Optional hook, run before the player is checked against the field. Does nothing unless specialised.
  //! @param pc_entt The player entity.
  void before_player_contact_check( entt::entity pc_entt );

  //! @brief Optional hook, run when a new hazard cell is added. Does nothing unless specialised.
  //! @param entity The new hazard cell entity.
  //! @param pos The new cell's position.
  void on_cell_promoted( entt::entity entity, const Cmp::Position &pos );

  //! @brief The scene this system was last configured for, see configure().
  Cmp::SceneSettings::SceneId m_scene{ Cmp::SceneSettings::SceneId::GRAVEYARD };

  //! @brief Spatial index of this system's hazard cells (one bucket per grid cell), used to track the
  //! structure of the field as it spreads.
  PathFinding::SpatialHashGrid m_field_sm;

private:
  //! @brief Once per spread period, grow every field of this hazard type (each HazardTraits::FieldType entity) by at
  //! most one cell, see spread_field(). Fields grow independently, so one field can't starve another.
  //! @param dt Frame delta, accumulated into m_spread_update_timer
  //! @return The positions of the cells added, at most one per field.
  std::vector<sf::Vector2f> update_hazard_field( sf::Time dt );

  //! @brief Try to grow one field by one cell. For each active cell of the field (FieldCell::field == `field_entt`):
  //!   a. Check adjacent positions for candidate cells (obstacles, plus open floor if
  //!   HazardTraits::spreads_to_open_floor) that are not reserved and not already hazard cells.
  //!   b. Use a random 1-in-(HazardTraits::odds + 1) chance to convert an adjacent candidate into a new hazard cell,
  //!   and stop at the first one converted.
  //!   c. Count adjacent hazard cells; if surrounded by 4 or more, mark the cell inactive to stop further spreading.
  //! @param field_entt The field entity to grow.
  //! @return The position of the new cell, or nullopt if the field didn't grow this tick.
  std::optional<sf::Vector2f> spread_field( entt::entity field_entt );

  //! @brief Log a warning, once per configure(), if any hazard cell's field entity no longer exists. Such a cell is
  //! orphaned: it still harms whoever stands in it but never spreads again.
  void warn_orphaned_cells();

  //! @brief View of the world tiles (Cmp::WorldTile) a field may start on or spread into, before the
  //! reserved-positions check: excludes obstacle caps, walls, loot/NPC containers and existing hazard cells.
  auto candidate_view();

  //! @brief Whether `entity` would appear in candidate_view(), for entities found via m_world_tile_sm instead of the view.
  //! @param entity Any entity, possibly invalid.
  bool in_candidate_view( entt::entity entity );

  //! @brief Whether a candidate_view() entity can become a hazard cell: an obstacle's main block, or open
  //! floor when HazardTraits::spreads_to_open_floor. In the crypt obstacles are never candidates.
  //! @param entity Entity from candidate_view().
  bool is_candidate( entt::entity entity );

  //! @brief Whether a quest item (crypt key or crypt objective jar) lies on this cell. These block the field so a level
  //! can't become unwinnable.
  //! @param pos The cell to test.
  bool holds_protected_item( const Cmp::Position &pos );

  //! @brief Whether a crypt chest stands on this cell. Chests sit in a room's wall line, so the field stops at them
  //! as it does at walls, rather than swallowing them and leaking through the gap.
  //! @param pos The cell to test.
  bool holds_chest( const Cmp::Position &pos ) const;

  //! @brief Whether `pos` overlaps any of the protected areas given to configure().
  //! @param pos The cell to test.
  bool in_protected_area( const Cmp::Position &pos ) const;

  //! @brief Check for player collision with hazard fields. Each overlapping cell is passed to the
  //! on_player_contact() hook, which applies damage or instant death for its hazard type.
  void check_player_hazard_field_collision();

  //! @brief Convert an obstacle or open floor entity into an active hazard cell: transfers its spatial-hash reservation,
  //! removes the cell from the NPC navmesh and attaches the hazard/anim/z-order/pathfinding components.
  //! @param entity The obstacle/floor entity to promote.
  //! @param pos The entity's current position. Taken by value: remove_obstacle() destroys cap entities, which can
  //! swap-and-pop the Cmp::Position storage a caller's reference points into.
  //! @param reserved_sm The locked reserved-positions grid, or nullptr if it has expired.
  //! @param field_entt The field entity the new cell belongs to (see Cmp::Hazard::FieldCell::field).
  void promote_to_hazard_cell( entt::entity entity, const Cmp::Position pos, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
                               entt::entity field_entt );

  //! @brief Clear m_field_sm and repopulate it from every HazardType entity currently in the registry.
  void rebuild_field_sm();

  //! @brief Pixel rects the field may not seed or spread into, see configure().
  std::vector<sf::FloatRect> m_protected_areas;

  //! @brief Gameplay time elapsed since the last hazard field update.
  //!
  sf::Time m_spread_update_timer{ sf::Time::Zero };

  sf::Time m_dmg_timer{ sf::Time::Zero };

  //! @brief Whether warn_orphaned_cells() has already warned since the last configure().
  bool m_warned_orphans{ false };

  //! @brief Positions occupied by entities that procgen/algorithmic code must not modify.
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;

  //! @brief NPC pathfinding navmesh, so NPCs stop routing over cells the field spreads into.
  PathFinding::SpatialHashGridWeakPtr m_npc_navmesh;

  //! @brief World-tile lookup, so spreading only checks the 3x3 cells around each hazard cell.
  PathFinding::SpatialHashGridWeakPtr m_world_tile_sm;

  //! @brief Loot drops, destroyed when the field spreads onto their cell.
  PathFinding::SpatialHashGridWeakPtr m_loot_sm;

  //! @brief Ground world items (see Scene::m_item_sm).
  PathFinding::SpatialHashGridWeakPtr m_item_sm;

  //! @brief Sinkhole/corruption cells (see Scene::m_hazard_sm).
  PathFinding::SpatialHashGridWeakPtr m_hazard_sm;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_THREATS_HAZARDFIELDSYSTEM_HPP__
