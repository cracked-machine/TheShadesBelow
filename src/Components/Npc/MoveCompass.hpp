#ifndef SRC_COMPONENTS_NPC_MOVECOMPASS_HPP__
#define SRC_COMPONENTS_NPC_MOVECOMPASS_HPP__

#include <PathFinding/SpatialHashGrid.hpp>

namespace Game::Cmp::Npc
{

//! @brief Which neighbouring cells an NPC may step to when pathfinding, see "movement": { "compass" } in npc.json.
class MoveCompass
{
public:
  explicit MoveCompass( PathFinding::QueryCompass compass )
      : m_compass( compass )
  {
  }

  [[nodiscard]] PathFinding::QueryCompass get_compass() const { return m_compass; }
  void set_compass( PathFinding::QueryCompass compass ) { m_compass = compass; }

private:
  PathFinding::QueryCompass m_compass;
};

} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_MOVECOMPASS_HPP__
