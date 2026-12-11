#ifndef SRC_CMP_SCENESETTINGS_FULLMAPVIEW_HPP__
#define SRC_CMP_SCENESETTINGS_FULLMAPVIEW_HPP__

namespace Game::Cmp::SceneSettings
{

//! @brief Scene-level debug setting that widens the world view to fit the whole scene map, e.g. via the F11
//! debug/cheat key. Only acted on in debug builds, see RenderGameSystem::update_camera().
struct FullMapView
{
  //! @brief Whether the world view shows the whole map instead of following the player.
  bool enabled{ false };
};

} // namespace Game::Cmp::SceneSettings

#endif // SRC_CMP_SCENESETTINGS_FULLMAPVIEW_HPP__
