#ifndef SRC_CMP_SCENESETTINGS_CONTINUEALLOWED_HPP__
#define SRC_CMP_SCENESETTINGS_CONTINUEALLOWED_HPP__

namespace Game::Cmp::SceneSettings
{

//! @brief Scene-level setting: whether the scene's continue key is active, e.g. once the level complete tally has finished
//! (Scene::LevelCompleteScene). Read by SceneInputRouter.
struct ContinueAllowed
{
  //! @brief Whether the continue key is active.
  bool value{ false };
};

} // namespace Game::Cmp::SceneSettings

#endif // SRC_CMP_SCENESETTINGS_CONTINUEALLOWED_HPP__
