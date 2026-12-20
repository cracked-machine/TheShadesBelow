#ifndef SRC_SYSTEMS_VILLAGEHORSESYSTEM_HPP__
#define SRC_SYSTEMS_VILLAGEHORSESYSTEM_HPP__

#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <entt/signal/fwd.hpp>

#include <optional>

namespace Game::Events
{
struct PlayerActionEvent;
struct TooltipClosedEvent;
} // namespace Game::Events

namespace Game::Sys
{

//! @brief The end of the game: the player's horse, left somewhere in the village, found once they're back from the university.
//! @details spawn() places the horse (Cmp::Horse::MultiBlock, "sprite.graveyard.horse") on a random patch of free
//!          ground beside a village path when the player comes out of the university (see Scene::VillageScene::on_enter()).
//!          Pressing E while facing it raises Events::HorseFoundEvent, whose pausing tooltip ("horse_found") ends the
//!          game once it closes: Events::SceneManagerEvent::Type::GAME_COMPLETE.
class VillageHorseSystem : public BaseSystem
{
public:
  //! @brief Construct a new VillageHorseSystem object
  //! @param reg
  //! @param window
  //! @param sound_bank
  //! @param scenemanager_event_dispatcher Receives Events::SceneManagerEvent::Type::GAME_COMPLETE.
  VillageHorseSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank, entt::dispatcher &scenemanager_event_dispatcher );

  //! @brief Set the scene-owned grids spawn() reads and the horse is added to (or removed from).
  //! @param npc_navmesh Generic NPC navmesh: the horse's cells are removed from it.
  //! @param ghost_navmesh Ghost navmesh: the horse's cells are removed from it.
  //! @param player_navmesh Blocking obstacles: rules out cells, and the horse's blocking cells are added to it.
  //! @param reserved_sm Scene structures: rules out cells, and the horse's cells are added to it.
  //! @param item_sm Ground world items: rules out cells.
  //! @param world_tile_sm World tiles, see Scene::m_world_tile_sm.
  void init( const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &ghost_navmesh,
             const PathFinding::SpatialHashGridSharedPtr &player_navmesh, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
             const PathFinding::SpatialHashGridSharedPtr &item_sm, const PathFinding::SpatialHashGridSharedPtr &world_tile_sm );

  //! @brief Start over for a new village: the horse has yet to be found.
  void reset() { m_found = false; }

  //! @brief Place the horse on a random patch of free ground beside a village path. Does nothing if there already is one.
  //! Call after the buildings, pathways and navmeshes exist.
  //! @param map_grid_size Map size in grid cells.
  void spawn( sf::Vector2u map_grid_size );

  //! @brief World bounds of the horse, or std::nullopt if there is none (e.g. spawn() found nowhere to put it).
  [[nodiscard]] std::optional<sf::FloatRect> get_horse_bounds();

  //! @brief Track E key releases, so one press finds the horse once (see on_player_action()).
  void update();

private:
  //! @brief Raise Events::HorseFoundEvent on a new E press while the player faces the horse.
  //! @param ev
  void on_player_action( const Events::PlayerActionEvent &ev );

  //! @brief End the game once the "horse_found" tooltip closes.
  //! @param event
  void on_tooltip_closed( const Events::TooltipClosedEvent &event );

  //! @brief Whether nothing can stop the horse going on `cell`: free ground (not a path, wall, obstacle, item or
  //! building) with a world tile under it, and nobody standing there.
  //! @param cell
  [[nodiscard]] bool is_free_ground( sf::Vector2i cell );

  //! @brief Add the horse's blocking cells to the scene's navmeshes, as create_*_navmesh() would have at scene init.
  //! @param horse_entt
  void sync_navmeshes( entt::entity horse_entt );

  entt::dispatcher &m_scenemanager_event_dispatcher;

  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_npc_navmesh;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_ghost_navmesh;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_player_navmesh;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_item_sm;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_world_tile_sm;

  //! @brief E is held down: further ACTIVATE events are the same press.
  bool m_activate_held{ false };

  //! @brief An ACTIVATE arrived since the last update(), see m_activate_held.
  bool m_activate_seen{ false };

  //! @brief The "horse_found" tooltip has closed: the end of the game is queued.
  bool m_found{ false };
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_VILLAGEHORSESYSTEM_HPP__
