#ifndef SRC_COMPONENTS_NPC_FACING_HPP__
#define SRC_COMPONENTS_NPC_FACING_HPP__

namespace Game::Cmp::Npc
{

//! @brief Which way an NPC's sprite faces, with one rule while moving and one while stationary (Cmp::Direction is
//! zero). See "facing" in npc.json. An NPC without a Facing has its sprite left alone by NpcSystem.
//! The facing picks a sprite from Cmp::Npc::NPC::sprite_type_list, see there.
struct Facing
{
  enum class Towards {
    //! @brief Always face east.
    EAST,
    //! @brief Always face west.
    WEST,
    //! @brief Moving: along Cmp::Direction, the step pathfinding chose toward the target.
    //! Stationary: keep the last facing.
    TARGET,
    //! @brief Face the player.
    PLAYER,
  };

  Towards moving{ Towards::TARGET };
  Towards stationary{ Towards::TARGET };
};

} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_FACING_HPP__
