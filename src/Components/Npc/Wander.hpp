#ifndef SRC_COMPONENTS_NPC_WANDER_HPP__
#define SRC_COMPONENTS_NPC_WANDER_HPP__

#include <Utils/Cardinal.hpp>

namespace Game::Cmp::Npc
{

//! @brief The NPC wanders at random instead of pathfinding, see "wander" in npc.json (optional; when present, it replaces
//! A* pathfinding for this NPC). It picks a random cardinal direction, walks 1..walk_max cells straight that way, then
//! picks again; a blocked cell ends the walk early. Driven by NpcSystem::update_wander.
struct Wander
{
  //! @brief The longest straight walk, in cells, see "wander": { "walk_max" } in npc.json
  int walk_max{ 1 };

  //! @brief The direction of the walk under way
  Utils::Cardinal direction;

  //! @brief Cells left of the walk under way; 0 picks a new direction and length on the next pathfinding tick
  int steps_remaining{ 0 };
};

} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_WANDER_HPP__
