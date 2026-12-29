#ifndef SRC_SYSTEMS_UNIVERSITYSECRETPASSAGESYSTEM_HPP__
#define SRC_SYSTEMS_UNIVERSITYSECRETPASSAGESYSTEM_HPP__

#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/System/Time.hpp>
#include <entt/entity/entity.hpp>

#include <cstddef>

namespace Game::Events
{
struct PlayerActionEvent;
}

namespace Game::Sys
{

//! @brief The university's secret passages (Cmp::University::SecretPassage) and the storage holding what opens them, all
//!        placed by ProcGen::UniversityBuildingGenerator.
//! @details A closed passage door (Cmp::University::SecretPassageDoor) the player is facing opens one of three ways:
//!          - Swinging the shovel at it (ATTACK) wears its end down by Cmp::Persist::DiggingDamagePerHit a hit, at the
//!            digging cooldown, with the dig sounds, particles and cracks. The door hit is selected
//!            (Cmp::SelectedPosition) until the cooldown is over, as ActionSystem does for obstacles. Once worn through,
//!            the end opens with "door_breaking". A swing at nothing plays the "axe_whip" swipe.
//!          - Pressing E (ACTIVATE) holding an "item.bomb" uses it up and lights a kBombFuse fuse against the end; then
//!            the end opens with "bomb_detonate" and "door_breaking". Nothing else is harmed.
//!          - Pressing E holding an "item.passagekey" uses it up and quietly opens both ends with "crypt_open".
//!          Smashing or blowing an end open raises Events::PlayerNoiseEvent there, which turns the Watchmen on screen
//!          towards it. Pressing E next to a TNT barrel (Cmp::University::TntBarrel) or passage key chest
//!          (Cmp::University::PassageKeyChest) puts an "item.bomb" or "item.passagekey" in a free inventory slot and
//!          destroys it; with no free slot nothing happens, so the player can come back.
class UniversitySecretPassageSystem : public BaseSystem
{
public:
  //! @brief Construct a new UniversitySecretPassageSystem object
  UniversitySecretPassageSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Set the scene-owned grids that opened doors and storage are synced to.
  //! @param npc_navmesh Generic NPC navmesh: an opened door's or storage tile's cell joins it.
  //! @param watchman_navmesh The Watchmen's navmesh: likewise.
  //! @param reserved_sm Scene structures: holds the closed doors and the storage.
  //! @param building_sm The building grid: holds the wall caps.
  void init(
      const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &watchman_navmesh,
      const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &building_sm
  );

  //! @brief Burn down the bomb fuses, and blow open the ends whose fuse is out.
  void update( sf::Time dt );

private:
  //! @brief Fuse of a bomb set against a passage door.
  static constexpr sf::Time kBombFuse{ sf::seconds( 1.5f ) };

  //! @brief A passage door end: the passage entity and the index of the end.
  struct DoorEnd
  {
    entt::entity passage{ entt::null };
    std::size_t end{ 0 };
    //! @brief The door the player is facing.
    entt::entity door{ entt::null };
  };

  //! @brief Swing the shovel on ATTACK; use a bomb or key on a door, or open storage, on ACTIVATE.
  void on_player_action( const Events::PlayerActionEvent &event );

  //! @brief The closed passage door the player is facing, if any.
  [[nodiscard]] DoorEnd faced_door();

  //! @brief A shovel swing: a hit on the door faced, or the swipe at nothing.
  void swing_shovel();

  //! @brief Use the held bomb or passage key on the door faced, if any.
  void use_on_door();

  //! @brief Open the TNT barrel or passage key chest the player is next to, if any.
  void open_storage();

  //! @brief Open an end that was smashed or blown open: "door_breaking", and the Watchmen on screen turn towards it.
  void break_open( entt::entity passage, std::size_t end );

  //! @brief Open one end of a passage, see Factory::University::open_secret_end().
  void open_end( entt::entity passage, std::size_t end );

  //! @brief Whether a bomb fuse was burning at the last update(), so "bomb_fuse" is stopped once none is.
  bool m_fuse_burning{ false };
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_npc_navmesh;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_watchman_navmesh;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_building_sm;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_UNIVERSITYSECRETPASSAGESYSTEM_HPP__
