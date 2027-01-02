#ifndef SRC_CMPS_PLAYER_WEAPONMODS_HPP_
#define SRC_CMPS_PLAYER_WEAPONMODS_HPP_

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <optional>

namespace Game::Cmp::Player
{

//! @brief Where the weapon-mod overlay (Sys::WeaponModOverlaySystem) draws its panel. Lives on the player entity.
//! @details The installed mods themselves live on their own Cmp::Player::WeaponModSlot entities, one per socket.
struct WeaponMods
{
  //! @brief Whether a screen position is over the overlay's panel. Always false while the overlay is closed.
  //! @param pos Screen (window pixel) position, e.g. the mouse position.
  [[nodiscard]] bool over_panel( sf::Vector2f pos ) const { return m_panel_rect and m_panel_rect->contains( pos ); }

  //! @brief Screen rect of the overlay's panel. Written by Sys::WeaponModOverlaySystem every frame it is open, and
  //! unset while it is closed. A drag released outside it drops into the world.
  std::optional<sf::FloatRect> m_panel_rect;
};

} // namespace Game::Cmp::Player

#endif // SRC_CMPS_PLAYER_WEAPONMODS_HPP_
