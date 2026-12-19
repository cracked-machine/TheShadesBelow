#ifndef SRC_COMPONENTS_PERSISTENT_WORMHOLEWAITFORPLAYER_HPP__
#define SRC_COMPONENTS_PERSISTENT_WORMHOLEWAITFORPLAYER_HPP__

#include <Components/Persistent/BasePersistent.hpp>
namespace Game::Cmp::Persist
{

//! @brief Whether a wormhole holds its jump candidates until the player is also in the singularity (true), or
//! teleports as soon as every actor in the singularity, e.g. a lone NPC, has finished its countdown (false).
//! @note Read by Sys::WormholeSystem.
class WormHoleWaitForPlayer : public BasePersistent<bool>
{
public:
  //! @brief Construct the setting.
  //! @param value true to make the wormhole wait for the player.
  WormHoleWaitForPlayer( bool value = false )
      : BasePersistent<bool>( value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "WormHoleWaitForPlayer"; }
  //! @brief Returns the display description for this setting (unset; see persist.json).
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_WORMHOLEWAITFORPLAYER_HPP__
