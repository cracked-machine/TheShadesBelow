#ifndef SRC_SYSTEMS_VILLAGESIGNPOSTSYSTEM_HPP__
#define SRC_SYSTEMS_VILLAGESIGNPOSTSYSTEM_HPP__

#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>
#include <Systems/Stores/StoreKey.hpp>

#include <SFML/System/Vector2.hpp>

#include <vector>

namespace Game::Sys
{

//! @brief Signposts beside the village pathways, pointing east or west toward the school, once Dr Knox has gone in.
//! @details plan() decides every signpost up front at scene init: the map is divided into a grid of
//!          Cmp::Persist::VillageSignpostGridDivisions sections per side, and each section gets at most one signpost, on a
//!          free ground cell next to a pathway (never on the path itself, nor where a wall or other obstacle is). Once
//!          Dr Knox has despawned inside the school (Cmp::Village::SchoolEntrance is open) and every NPC footprint
//!          (Cmp::Npc::NpcFootstep) has faded, update() places them all at once as blocking obstacles
//!          (Cmp::Village::Signpost). A signpost whose cell is occupied at that moment waits until it clears.
class VillageSignpostSystem : public BaseSystem
{
public:
  //! @brief Construct a new VillageSignpostSystem object
  //! @param reg
  //! @param window
  //! @param sound_bank
  VillageSignpostSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
      : BaseSystem( reg, window, sound_bank )
  {
  }

  //! @brief Set the scene-owned grids plan() reads and placed signposts are added to (or removed from).
  //! @param npc_navmesh Generic NPC navmesh: a signpost cell is removed from it.
  //! @param ghost_navmesh Ghost navmesh: a signpost cell is removed from it.
  //! @param player_navmesh Blocking obstacles: rules out cells at plan time, and each signpost is added to it.
  //! @param reserved_sm Scene structures: rules out cells at plan time, and each signpost is added to it.
  //! @param item_sm Ground world items: a signpost waits while an item lies on its cell.
  void init( const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &ghost_navmesh,
             const PathFinding::SpatialHashGridSharedPtr &player_navmesh, const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
             const PathFinding::SpatialHashGridSharedPtr &item_sm );

  //! @brief Decide where every signpost goes and which way it points. Call once per village, after the buildings,
  //! the school (ProcGen::VillageBuildingGenerator::mark_school()), the pathways and the navmeshes exist.
  //! @param map_grid_size Map size in grid cells.
  void plan( sf::Vector2u map_grid_size );

  //! @brief Once Dr Knox and his footprints are gone, place every planned signpost whose cell is free.
  void update();

private:
  //! @brief A signpost decided by plan(), not yet placed.
  struct PlannedSignpost
  {
    //! @brief Top-left world pixel position of its cell.
    sf::Vector2f pos_px;
    //! @brief "sprite.village.school.sign.east" or "sprite.village.school.sign.west", pointing toward the school.
    Sys::SpriteKey sprite;
  };

  //! @brief Whether Dr Knox has gone into the school and every NPC footprint has faded.
  [[nodiscard]] bool knox_gone();

  //! @brief Whether nothing is on a cell right now: the player, an NPC (or its next step), or a ground item.
  //! @param pos_px Top-left world pixel position of the cell.
  [[nodiscard]] bool is_cell_free( sf::Vector2f pos_px );

  //! @brief Create a blocking signpost and add it to the scene's grids.
  //! @param signpost
  void place( const PlannedSignpost &signpost );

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

  //! @brief Signposts decided by plan() and not yet placed.
  std::vector<PlannedSignpost> m_planned;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_VILLAGESIGNPOSTSYSTEM_HPP__
