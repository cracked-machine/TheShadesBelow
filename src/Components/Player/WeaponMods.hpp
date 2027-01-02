#ifndef SRC_CMPS_PLAYER_WEAPONMODS_HPP_
#define SRC_CMPS_PLAYER_WEAPONMODS_HPP_

#include <Systems/Stores/StoreKey.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>

namespace Game::Cmp::Player
{

//! @brief The weapon mods the player has installed, one per part, and where the weapon-mod overlay
//! (Sys::WeaponModOverlaySystem) draws their sockets. Lives on the player entity, so the installed mods are carried
//! across scenes by Scene::RegistryTransfer::xfer_player_entt.
//! @details A part's mod can only be installed in that part's socket, see part_of(). Mods are installed, removed and
//! swapped by dragging them between the inventory and the overlay, see Events::ExchangeWeaponModEvent and
//! Events::DropWeaponModEvent.
struct WeaponMods
{
  //! @brief The weapon parts a mod can be installed in.
  enum class Part : uint8_t {
    //! @brief The handle socket
    HANDLE,
    //! @brief The shaft socket
    SHAFT,
    //! @brief The collar socket
    COLLAR,
    //! @brief The blade socket
    BLADE,
    //! @brief The tip socket
    TIP
  };

  //! @brief The number of parts (and sockets).
  static constexpr std::size_t kPartCount = 5;

  //! @brief One part's fixed data.
  struct PartInfo
  {
    //! @brief The part
    Part part;
    //! @brief The mod items that fit this part, see res/json/items.json: an item key, or a key prefix ending with
    //! '*', see Sys::StoreKey::matches.
    std::string_view item_pattern;
    //! @brief The name of the part's socket ui_outline in res/ui/weaponmod.json.
    std::string_view outline_name;
    //! @brief The name of the ui_icon in res/ui/weaponmod.json that shows the part's installed mod.
    std::string_view icon_name;
  };

  //! @brief Every part's fixed data, indexed by Part.
  static constexpr std::array<PartInfo, kPartCount> kParts{ {
      { .part = Part::HANDLE, .item_pattern = "item.weapon.mods.handle.*", .outline_name = "handle_outline", .icon_name = "handle_icon", },
      { .part = Part::SHAFT, .item_pattern = "item.weapon.mods.shaft.*", .outline_name = "shaft_outline", .icon_name = "shaft_icon", },
      { .part = Part::COLLAR, .item_pattern = "item.weapon.mods.collar.*", .outline_name = "collar_outline", .icon_name = "collar_icon", },
      { .part = Part::BLADE, .item_pattern = "item.weapon.mods.blade.*", .outline_name = "blade_outline", .icon_name = "blade_icon", },
      { .part = Part::TIP, .item_pattern = "item.weapon.mods.tip.*", .outline_name = "tip_outline", .icon_name = "tip_icon", },
  } };

  //! @brief The fixed data of a part.
  [[nodiscard]] static constexpr const PartInfo &info( Part part ) { return kParts.at( static_cast<std::size_t>( part ) ); }

  //! @brief The part a mod item fits.
  //! @param item_key The item, e.g. "item.weapon.mods.blade.serrated".
  //! @return The first part whose item_pattern `item_key` matches, or std::nullopt if it is not a weapon mod.
  [[nodiscard]] static std::optional<Part> part_of( const Sys::ItemKey &item_key )
  {
    for ( const auto &part_info : kParts )
    {
      if ( item_key.matches( part_info.item_pattern ) ) return part_info.part;
    }
    return std::nullopt;
  }

  //! @brief The mod installed in a part: empty if none.
  [[nodiscard]] const Sys::ItemKey &at( Part part ) const
  {
    switch ( part )
    {
      case Part::HANDLE:
        return handle_mod;
      case Part::SHAFT:
        return shaft_mod;
      case Part::COLLAR:
        return collar_mod;
      case Part::BLADE:
        return blade_mod;
      case Part::TIP:
        return tip_mod;
    }
    return tip_mod; // unreachable: every Part is handled above
  }

  //! @brief The mod installed in a part: empty if none.
  [[nodiscard]] Sys::ItemKey &at( Part part ) { return const_cast<Sys::ItemKey &>( std::as_const( *this ).at( part ) ); }

  //! @brief The socket under a screen position, if the overlay is open.
  //! @param pos Screen (window pixel) position, e.g. the mouse position.
  //! @return The socket's part, or std::nullopt if pos is over no socket.
  [[nodiscard]] std::optional<Part> socket_at( sf::Vector2f pos ) const
  {
    for ( const auto &part_info : kParts )
    {
      const auto &rect = m_socket_rects.at( static_cast<std::size_t>( part_info.part ) );
      if ( rect and rect->contains( pos ) ) return part_info.part;
    }
    return std::nullopt;
  }

  //! @brief Whether a screen position is over the overlay's panel. Always false while the overlay is closed.
  //! @param pos Screen (window pixel) position, e.g. the mouse position.
  [[nodiscard]] bool over_panel( sf::Vector2f pos ) const { return m_panel_rect and m_panel_rect->contains( pos ); }

  Sys::ItemKey handle_mod;
  Sys::ItemKey shaft_mod;
  Sys::ItemKey collar_mod;
  Sys::ItemKey blade_mod;
  Sys::ItemKey tip_mod;

  //! @brief Screen rect of each part's socket, indexed by Part. Written by Sys::WeaponModOverlaySystem every frame it
  //! is open, and unset while it is closed.
  std::array<std::optional<sf::FloatRect>, kPartCount> m_socket_rects{};

  //! @brief Screen rect of the overlay's panel. Written by Sys::WeaponModOverlaySystem every frame it is open, and
  //! unset while it is closed. A drag released outside it drops into the world.
  std::optional<sf::FloatRect> m_panel_rect;
};

} // namespace Game::Cmp::Player

#endif // SRC_CMPS_PLAYER_WEAPONMODS_HPP_
