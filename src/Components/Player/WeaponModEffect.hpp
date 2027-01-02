#ifndef SRC_CMPS_PLAYER_WEAPONMODEFFECT_HPP_
#define SRC_CMPS_PLAYER_WEAPONMODEFFECT_HPP_

#include <cstdint>

namespace Game::Cmp::Player
{

//! @brief The special ability a weapon mod gives the shovel while it is installed, see "weapon_mod.effect" in
//! res/json/items.json and Cmp::Player::WeaponModSlot. Query it with Utils::Player::has_weapon_mod_effect().
enum class WeaponModEffect : uint8_t {
  //! @brief Killing a plant with the shovel skips the stat and toxidrome penalty of its destroy_action. Its
  //! side_effects and drops still happen. JSON "no_plant_penalty".
  NO_PLANT_PENALTY,
  //! @brief The shovel takes no wear from any use. JSON "no_wear".
  NO_WEAR,
  //! @brief Grave loot adds no infamy: its spawn_action infamy is dropped both when the grave is opened
  //! (Sys::GraveSystem) and when an item is picked up (Sys::InventorySystem). JSON "no_grave_infamy".
  NO_GRAVE_INFAMY,
  //! @brief Shovel digs and hits also hit the obstacles, plants or NPCs in the 3x3 cells around the target. JSON
  //! "wide_footprint".
  WIDE_FOOTPRINT,
  //! @brief A shovel hit destroys the obstacle, plant or NPC outright. JSON "one_shot".
  ONE_SHOT
};

} // namespace Game::Cmp::Player

#endif // SRC_CMPS_PLAYER_WEAPONMODEFFECT_HPP_
