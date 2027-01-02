#ifndef SRC_CMPS_PLAYER_WEAPONMODSLOT_HPP_
#define SRC_CMPS_PLAYER_WEAPONMODSLOT_HPP_

#include <Components/Inventory/WorldItem.hpp>
#include <Components/Player/WeaponModEffect.hpp>
#include <Systems/Stores/StoreKey.hpp>

#include <SFML/Graphics/Rect.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace Game::Cmp::Player
{

//! @brief One weapon-mod socket of the player's shovel and the mod installed in it.
//! @details Every socket always exists as its own entity, one per Part, whether a mod is installed or not (see
//! Factory::Player::ensure_weapon_mod_slots), and is carried across scenes by Scene::RegistryTransfer::xfer_player_slots.
//! A part's mod can only be installed in that part's socket, see part_of(). Mods are installed, removed and swapped by
//! dragging them between the inventory and the weapon-mod overlay (Sys::WeaponModOverlaySystem), see
//! Events::ExchangeWeaponModEvent and Events::DropWeaponModEvent. Gameplay systems read the installed mods' effects
//! through Utils::Player::has_weapon_mod_effect().
struct WeaponModSlot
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
  //! @param item_key The item, e.g. "item.weapon.mods.blade.basic".
  //! @return The first part whose item_pattern `item_key` matches, or std::nullopt if it is not a weapon mod.
  [[nodiscard]] static std::optional<Part> part_of( const Sys::ItemKey &item_key )
  {
    for ( const auto &part_info : kParts )
    {
      if ( item_key.matches( part_info.item_pattern ) ) return part_info.part;
    }
    return std::nullopt;
  }

  //! @brief Whether no mod is installed.
  [[nodiscard]] bool empty() const { return m_mod.empty(); }

  //! @brief Install a mod, taking its effect from items.json ("weapon_mod.effect").
  //! @param mod The mod's item data, e.g. Sys::ItemStore::instance().get( key ).
  void install( const WorldItem &mod )
  {
    m_mod = mod.item_type;
    m_effect = mod.weapon_mod_effect();
  }

  //! @brief Remove the installed mod, if any, and its effect.
  void clear()
  {
    m_mod = Sys::ItemKey{};
    m_effect.reset();
  }

  //! @brief The socket's part, fixed for the life of the slot.
  Part m_part{ Part::HANDLE };

  //! @brief The installed mod, or empty if none. Set with install() and clear(), so it always agrees with m_effect.
  Sys::ItemKey m_mod;

  //! @brief The installed mod's effect, or std::nullopt if no mod is installed or the mod has none.
  std::optional<WeaponModEffect> m_effect;

  //! @brief Screen rect of the socket. Written by Sys::WeaponModOverlaySystem every frame it is open, and unset while
  //! it is closed. Hit-tested by Sys::SceneInputRouter for mod drags.
  std::optional<sf::FloatRect> m_screen_rect;
};

} // namespace Game::Cmp::Player

#endif // SRC_CMPS_PLAYER_WEAPONMODSLOT_HPP_
