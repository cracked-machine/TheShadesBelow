#ifndef SRC_COMPONENTS_NPC_NAVLAYER_HPP__
#define SRC_COMPONENTS_NPC_NAVLAYER_HPP__

#include <PathFinding/SmartPointers.hpp>

namespace Game::Cmp::Npc
{

//! @brief The navmesh this NPC walks on, chosen by Factory::Npc::create_npc. An NPC is only ever on one navmesh.
//! An NPC without a NavLayer is on no navmesh.
struct NavLayer
{
  //! @brief The navmesh. Expires if the scene rebuilds it.
  PathFinding::SpatialHashGridWeakPtr navmesh;
};

} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_NAVLAYER_HPP__
