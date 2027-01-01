#ifndef SRC_COMPONENTS_PERSISTENT_NPCGHOSTDIAGONALMOVEMENT_HPP__
#define SRC_COMPONENTS_PERSISTENT_NPCGHOSTDIAGONALMOVEMENT_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Whether ghost NPCs may pathfind diagonally (8-way), letting them sneak through corners.
//! @note Read by Utils::Npc::pathfind_toward() and the debug overlay's NPC path rendering.
class NpcGhostDiagonalMovement : public BasePersistentScalar<bool>
{
public:
  //! @brief Construct the ghost diagonal movement setting.
  //! @param value true to let ghosts pathfind diagonally.
  NpcGhostDiagonalMovement( bool value = true )
      : BasePersistentScalar<bool>( value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "NpcGhostDiagonalMovement"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_NPCGHOSTDIAGONALMOVEMENT_HPP__
