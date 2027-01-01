#ifndef SRC_COMPONENTS_PERSISTENT_UNIVERSITYMASKHIDESWALLS_HPP__
#define SRC_COMPONENTS_PERSISTENT_UNIVERSITYMASKHIDESWALLS_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Whether the university visibility mask also hides the walls, caps and doorways of hidden regions (those bordering no visible room or corridor). The map's outer wall is never hidden. See Sys::VisibilityMaskRenderSystem.
class UniversityMaskHidesWalls : public BasePersistentScalar<bool>
{
public:
  //! @brief Construct the setting.
  //! @param value true to hide the walls.
  UniversityMaskHidesWalls( bool value = false )
      : BasePersistentScalar<bool>( value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "UniversityMaskHidesWalls"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_UNIVERSITYMASKHIDESWALLS_HPP__
