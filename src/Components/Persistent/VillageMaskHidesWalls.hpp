#ifndef SRC_COMPONENTS_PERSISTENT_VILLAGEMASKHIDESWALLS_HPP__
#define SRC_COMPONENTS_PERSISTENT_VILLAGEMASKHIDESWALLS_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Whether the village visibility mask also hides building walls and their caps while the player is outside, not just the interiors. See Sys::VisibilityMaskRenderSystem.
class VillageMaskHidesWalls : public BasePersistentScalar<bool>
{
public:
  //! @brief Construct the setting.
  //! @param value true to hide the walls.
  VillageMaskHidesWalls( bool value = false )
      : BasePersistentScalar<bool>( value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "VillageMaskHidesWalls"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_VILLAGEMASKHIDESWALLS_HPP__
