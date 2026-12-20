#ifndef SRC_SCENECONTROL_EVENTS_SCENEMANAGEREVENT_HPP__
#define SRC_SCENECONTROL_EVENTS_SCENEMANAGEREVENT_HPP__
namespace Game::Events
{

//! @brief Requests that the SceneManager switch which scene is active, e.g. entering/exiting a level area or menu.
struct SceneManagerEvent
{
  //! @brief The scene transition being requested.
  enum class Type {
    //! @brief Close the application entirely.
    EXIT_GAME,
    //! @brief Open the settings menu scene.
    SETTINGS_MENU,
    //! @brief Close the settings menu scene, returning to the previous scene.
    EXIT_SETTINGS_MENU,
    //! @brief Begin a new game from the title scene.
    START_GAME,
    //! @brief Quit the current game, returning to the title scene.
    QUIT_GAME,
    //! @brief Enter the game-over scene, e.g. after the player dies.
    GAME_OVER,
    //! @brief Enter the level-complete scene.
    LEVEL_COMPLETE,
    //! @brief Enter the crypt scene.
    ENTER_CRYPT,
    //! @brief Exit the crypt scene, returning to the graveyard scene.
    EXIT_CRYPT,
    //! @brief Enter the barber surgeon scene.
    ENTER_BARBERSURGEON,
    //! @brief Exit the barber surgeon scene, returning to the graveyard scene.
    EXIT_BARBERSURGEON,
    //! @brief Enter the lower floor of the ruin scene.
    ENTER_RUIN_LOWER,
    //! @brief Enter the upper floor of the ruin scene.
    ENTER_RUIN_UPPER,
    //! @brief Exit the upper floor of the ruin scene, returning to the lower floor.
    EXIT_RUIN_UPPER,
    //! @brief Exit the ruin scene, returning to the graveyard scene.
    EXIT_RUIN,
    //! @brief Enter the shop scene.
    ENTER_SHOP,
    //! @brief Exit the shop scene, returning to the graveyard scene.
    EXIT_SHOP,
    //! @brief Return to the title scene.
    RETURN_TO_TITLE,
    //! @brief Jump to the village scene (final level). Debug shortcut.
    ENTER_VILLAGE,
    //! @brief Enter the university scene: through the village university doorway once Dr Knox has gone in (see
    //! Sys::DrKnoxSystem), or the debug shortcut. Pushed over the village, which is kept for the return.
    ENTER_UNIVERSITY,
    //! @brief Exit the university scene, returning to the village scene: after confronting Dr Knox (see Sys::DrKnoxSystem).
    EXIT_UNIVERSITY,
    //! @brief Enter the game-complete scene at the end of the game: leaving it returns to the title scene.
    GAME_COMPLETE
  };

  //! @brief The scene transition requested by this event.
  Type m_type;
  //! @brief Construct a new SceneManagerEvent object
  //! @param type The scene transition being requested.
  explicit SceneManagerEvent( Type type )
      : m_type( type )
  {
  }
};

} // namespace Game::Events
#endif // SRC_SCENECONTROL_EVENTS_SCENEMANAGEREVENT_HPP__
