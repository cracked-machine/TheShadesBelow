#ifndef SRC_SYSTEMS_RENDER_WEAPONMODOVERLAYSYSTEM_HPP__
#define SRC_SYSTEMS_RENDER_WEAPONMODOVERLAYSYSTEM_HPP__

#include <Systems/Render/BaseOverlaySystem.hpp>
#include <Systems/Render/UiLayout.hpp>

#include <SFML/System/Time.hpp>

#include <memory>

// clang-format off
namespace Game::Cmp::Player { struct WeaponMods; }
// clang-format on

namespace Game::Sys
{

//! @brief Draws the weapon-mod overlay (outlines, icons and texts from res/ui/weaponmod.json) over the frozen gameplay
//! scene, with the player's installed mods (Cmp::Player::WeaponModSlot) in their sockets. While open it records the panel
//! rect in Cmp::Player::WeaponMods and each socket's rect in its Cmp::Player::WeaponModSlot, for SceneInputRouter to
//! hit-test mod drags against, and draws the item
//! being dragged (Cmp::InventoryDrag or Cmp::Player::WeaponModDrag) under the cursor. It is open while the scene's Cmp::SceneSettings::Paused reason is WEAPON_MOD, so gameplay is paused while it is
//! open. OverlayArbitrationSystem opens and closes it on Events::OverlayEvent WEAPON_MOD_TOGGLE.
class WeaponModOverlaySystem : public BaseOverlaySystem
{
public:
  //! @brief Construct a new Weapon Mod Overlay System object. Loads the layout from res/ui/weaponmod.json.
  //! @param reg
  //! @param window
  //! @param sound_bank
  WeaponModOverlaySystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief True while the weapon-mod overlay is open (Cmp::SceneSettings::Paused::Reason::WEAPON_MOD).
  [[nodiscard]] bool is_open();

  //! @brief Open the overlay: cancels any bow draw and pauses the sound effects. No-op if already paused for any reason.
  void open();

  //! @brief Close the overlay, clear its socket rects and any mod drag, and resume the sound effects. No-op if it is not
  //! open.
  void close();

  //! @brief Draw the overlay, if it is open.
  //! @param dt
  void update( sf::Time dt ) override;

private:
  //! @brief Record the panel rect in `mods_cmp` and each socket's rect in its Cmp::Player::WeaponModSlot, at the
  //! layout's current scale.
  //! @param mods_cmp The player's weapon-mod panel.
  void update_hit_rects( Cmp::Player::WeaponMods &mods_cmp );

  //! @brief Draw each installed mod's icon at its socket's ui_icon, except one being dragged out. Must be called inside
  //! the overlay's ImGui window.
  void render_installed_mods();

  //! @brief While an inventory item or an installed mod is being dragged, draw it faded and centred on the cursor, in
  //! front of every other ImGui window.
  void render_drag_icon();

  //! @brief Layout of the overlay, see res/ui/weaponmod.json.
  std::unique_ptr<Render::UiLayout> m_ui_layout;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_RENDER_WEAPONMODOVERLAYSYSTEM_HPP__
