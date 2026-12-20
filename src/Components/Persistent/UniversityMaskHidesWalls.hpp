#ifndef SRC_COMPONENTS_PERSISTENT_UNIVERSITYMASKHIDESWALLS_HPP__
#define SRC_COMPONENTS_PERSISTENT_UNIVERSITYMASKHIDESWALLS_HPP__

#include <Components/Persistent/BasePersistent.hpp>

namespace Game::Cmp::Persist
{

//! @brief Whether the university visibility mask also hides the walls, caps and doorways of hidden regions (those bordering no visible room, corridor or antechamber). The map's outer wall is never hidden. See Sys::VisibilityMaskRenderSystem.
class UniversityMaskHidesWalls : public BasePersistent<bool>
{
public:
  //! @brief Construct the setting.
  //! @param value true to hide the walls.
  UniversityMaskHidesWalls( bool value = false )
      : BasePersistent<bool>( value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "UniversityMaskHidesWalls"; }
  //! @brief Returns the display description for this setting (unset; see persist.json).
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_UNIVERSITYMASKHIDESWALLS_HPP__
