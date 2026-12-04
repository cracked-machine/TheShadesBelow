#ifndef SRC_COMPONENTS_PERSISTENT_VILLAGEMASKHIDESWALLS_HPP__
#define SRC_COMPONENTS_PERSISTENT_VILLAGEMASKHIDESWALLS_HPP__

#include <Components/Persistent/BasePersistent.hpp>

namespace Game::Cmp::Persist
{

//! @brief Whether the village visibility mask also hides building walls and their caps while the player is outside, not just the interiors. See Sys::VisibilityMaskRenderSystem.
class VillageMaskHidesWalls : public BasePersistent<bool>
{
public:
  //! @brief Construct the setting.
  //! @param value true to hide the walls.
  VillageMaskHidesWalls( bool value = false )
      : BasePersistent<bool>( value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "VillageMaskHidesWalls"; }
  //! @brief Returns the display description for this setting (unset; see persist.json).
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_VILLAGEMASKHIDESWALLS_HPP__
