#ifndef SRC_CMP_SCENESETTINGS_FOOTSTEPS_HPP__
#define SRC_CMP_SCENESETTINGS_FOOTSTEPS_HPP__

namespace Game::Cmp::SceneSettings
{

//! @brief Scene-level setting toggling footprints, set from the debug "Footsteps" panel (DebugOverlaySystem).
struct Footsteps
{
  //! @brief Whether the player leaves footprints.
  bool player{ true };
  //! @brief Whether NPCs leave footprints.
  bool npc{ true };
};

} // namespace Game::Cmp::SceneSettings

#endif // SRC_CMP_SCENESETTINGS_FOOTSTEPS_HPP__