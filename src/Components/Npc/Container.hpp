#ifndef SRC_COMPONENTS_NPC_CONTAINER_HPP__
#define SRC_COMPONENTS_NPC_CONTAINER_HPP__

#include <SFML/System/Time.hpp>
#include <Systems/Stores/StoreKey.hpp>
#include <utility>
namespace Game::Cmp::Npc
{

//! @brief Marks an entity as a lazily-spawned NPC container (e.g. a bones pile), which spawns a
//! real NPC when interacted with rather than existing as a live NPC itself.
class Container
{
public:
  Container( Sys::NpcKey npc_ss = "npc.skeleton", float spawn_delay = 1.f )
      : npc_sprite_sheet( std::move( npc_ss ) ),
        damage_timeout( sf::seconds( spawn_delay ) )
  {
  }
  Sys::NpcKey npc_sprite_sheet;
  sf::Time damage_timeout;
  sf::Time damage_timer{ sf::Time::Zero };
};

} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_CONTAINER_HPP__
