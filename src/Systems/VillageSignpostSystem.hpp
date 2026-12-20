#ifndef SRC_SYSTEMS_VILLAGESIGNPOSTSYSTEM_HPP__
#define SRC_SYSTEMS_VILLAGESIGNPOSTSYSTEM_HPP__

#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/System/Vector2.hpp>

#include <optional>
#include <vector>

namespace Game::Sys
{

//! @brief Signposts beside the village pathways, their panels rotated toward the player's current goal: the university
//!        once Dr Knox has gone in, then the player's horse once they're back from the university.
//! @details plan() decides where every signpost goes up front at scene init: the map is divided into a grid of
//!          Cmp::Persist::VillageSignpostGridDivisions sections per side, and each section gets at most one signpost, on a
//!          free ground cell next to a pathway (never on the path itself, nor where a wall or other obstacle is). Once
//!          Dr Knox has despawned inside the university (Cmp::Village::UniversityEntrance is open) the university doorway becomes the
//!          target, and once every NPC footprint (Cmp::Npc::NpcFootstep) has faded, update() places them all at once as
//!          blocking obstacles (Cmp::Village::Signpost, the post), each with a
//!          non-blocking Cmp::Village::SignpostPanel over it. A signpost whose cell is occupied at that moment waits until it
//!          clears; one whose cell has since been taken by a structure (e.g. the horse) is dropped. set_target_px()
//!          re-aims every signpost, placed or not, somewhere else; only the panels rotate.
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

  //! @brief Decide where every signpost goes. Call once per village, after the buildings, the university
  //! (ProcGen::VillageBuildingGenerator::mark_university()), the pathways and the navmeshes exist.
  //! @param map_grid_size Map size in grid cells.
  void plan( sf::Vector2u map_grid_size );

  //! @brief Once Dr Knox has gone in, point at the university; once he and his footprints are gone, place every planned
  //! signpost whose cell is free.
  void update();

  //! @brief Rotate every signpost panel, placed or still to be placed, toward `target_px`, e.g. the horse.
  //! @param target_px World pixel position to point toward.
  void set_target_px( sf::Vector2f target_px );

private:
  //! @brief Whether Dr Knox has despawned inside the university: the university doorway is open.
  [[nodiscard]] bool university_open();

  //! @brief Whether Dr Knox is gone and every NPC footprint has faded.
  [[nodiscard]] bool knox_gone();

  //! @brief The rotation, in degrees, for a panel at `pos_px` to point from its cell centre toward m_target_px. The
  //! panel sprite points east at 0 degrees. 0 while there is no target.
  //! @param pos_px Top-left world pixel position of the signpost's cell.
  [[nodiscard]] float panel_angle( sf::Vector2f pos_px ) const;

  //! @brief Whether a structure has been put on a cell since plan(), e.g. the horse: its signpost is dropped.
  //! @param pos_px Top-left world pixel position of the cell.
  [[nodiscard]] bool is_cell_reserved( sf::Vector2f pos_px );

  //! @brief Whether nothing is on a cell right now: the player, an NPC (or its next step), or a ground item.
  //! @param pos_px Top-left world pixel position of the cell.
  [[nodiscard]] bool is_cell_free( sf::Vector2f pos_px );

  //! @brief Create a blocking signpost post, add it to the scene's grids, and put a panel over it pointing toward
  //! m_target_px.
  //! @param pos_px Top-left world pixel position of its cell.
  void place( sf::Vector2f pos_px );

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

  //! @brief Top-left world pixel positions of the signposts decided by plan() and not yet placed.
  std::vector<sf::Vector2f> m_planned;

  //! @brief Where the signposts point: unset until Dr Knox has gone into the university, see update() and set_target_px().
  std::optional<sf::Vector2f> m_target_px;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_VILLAGESIGNPOSTSYSTEM_HPP__
