#ifndef SRC_COMPONENTS_PERSISTENT_SHOWSTACKMARKER_HPP__
#define SRC_COMPONENTS_PERSISTENT_SHOWSTACKMARKER_HPP__

#include <Components/Persistent/BasePersistent.hpp>

namespace Game::Cmp::Persist
{

//! @brief Whether a dropped world item stack (Cmp::Inventory::StackCount of 2 or more) is drawn as a pile of sprites with
//! its count. See RenderGameSystem::render_stack_pile() and HudOverlaySystem::render_world_stack_counts().
class ShowStackMarker : public BasePersistent<bool>
{
public:
  //! @brief Construct the setting.
  //! @param value true to show stack markers.
  ShowStackMarker( bool value = false )
      : BasePersistent<bool>( value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "ShowStackMarker"; }
  //! @brief Returns the display description for this setting (unset; see persist.json).
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_SHOWSTACKMARKER_HPP__
