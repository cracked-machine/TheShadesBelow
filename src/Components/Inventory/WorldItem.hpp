#ifndef SRC_COMPONENTS_INVENTORY_WORLDITEM_HPP__
#define SRC_COMPONENTS_INVENTORY_WORLDITEM_HPP__

#include <Components/Altar/Kind.hpp>
#include <Components/Player/WeaponModEffect.hpp>
#include <Components/Random.hpp>
#include <Components/Stats/ActionSet.hpp>
#include <Components/Stats/BaseActionFwd.hpp>
#include <Components/WeaponDamage.hpp>
#include <SFML/System/Time.hpp>
#include <Systems/Stores/StoreKey.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <typeindex>
#include <typeinfo>
#include <utility>

namespace Game::Cmp
{

//! @brief An item found in the world or placed in a players inventory slot.
//! @details This defines both the sprite type and the action effects associated with the item.
class WorldItem
{
public:
  //! @brief Determines if the item can be eaten, drunk or neither.
  enum class Consumable {
    //! @brief The item cannot be consumed.
    NONE,
    //! @brief The item can be eaten by the player.
    EDIBLE,
    //! @brief The item can be drunk by the player.
    DRINKABLE
  };

  //! @brief Construct a new, empty World Item object.
  WorldItem() = default;

  //! @brief Construct a new World Item object.
  //! @param item_type Item identifier, e.g. "item.shovel". See res/json/sprite_metadata.json.
  //! @param sprite_type The sprite used to render this item.
  //! @param sprite_index The frame of sprite_type to draw (items.json sprite.index).
  //! @param sprite_random_count If non-zero, each new sprite of this item is a random frame in [0, sprite_random_count) instead
  //! of sprite_index (items.json sprite.random; the frame count of sprite_type).
  //! @param damage_to_weapon Damage done to each weapon by this item ("damage_to_weapon" in items.json).
  //! @param consumable Whether the item can be eaten, drunk or neither.
  WorldItem( Sys::ItemKey item_type, Sys::SpriteKey sprite_type, std::size_t sprite_index, std::size_t sprite_random_count,
             const WeaponDamage &damage_to_weapon, Consumable consumable = Consumable::NONE )
      : item_type( std::move( item_type ) ),
        sprite_type( std::move( sprite_type ) ),
        m_sprite_index( sprite_index ),
        m_sprite_random_count( sprite_random_count ),
        m_damage_to_weapon( damage_to_weapon ),
        m_consumable( consumable )
  {
  }

  //! @brief Get the action/time pair keyed by ActionT. Every action is optional in items.json: if absent, a zeroed
  //! (no effect) action is inserted, so the returned timer is owned by this item. Use has_action() beforehand if
  //! "absent" must be told apart from "present but no effect".
  //! @note The caller includes the ActionT header (e.g. CarryAction.hpp), which completes ActionTimePair.
  template <typename ActionT>
  ActionTimePair &at()
  {
    return m_actions.at( std::type_index( typeid( ActionT ) ) );
  }

  //! @brief Get the action/time pair keyed by ActionT, or a shared zeroed (no effect) pair if absent.
  template <typename ActionT>
  const ActionTimePair &at() const
  {
    return m_actions.at( std::type_index( typeid( ActionT ) ) );
  }

  //! @brief Whether the item has an action keyed by ActionT.
  template <typename ActionT>
  [[nodiscard]] bool has_action() const
  {
    return m_actions.contains( std::type_index( typeid( ActionT ) ) );
  }

  // The getters below deduce their return types: a spelled-out BaseAction / std::optional<ActionReward> would need
  // BaseAction.hpp here. A missing action reads as no_action(), whose reward, rewards, spawn_npc and wear are empty.

  //! @brief Get a copy of the action keyed by ActionT (a Cmp::BaseAction), or a zeroed (no effect) action if absent.
  template <typename ActionT>
  [[nodiscard]] auto get_action() const
  {
    return at<ActionT>().action;
  }

  //! @brief Get the reward of the action keyed by ActionT.
  //! @return std::optional<ActionReward>: the reward, or std::nullopt if the item has no such action or the action has no reward.
  template <typename ActionT>
  [[nodiscard]] auto get_reward() const
  {
    return at<ActionT>().action.reward();
  }

  //! @brief Get all rewards of the action keyed by ActionT.
  //! @return ActionRewards: the rewards, empty if the item has no such action or the action has no reward.
  template <typename ActionT>
  [[nodiscard]] auto get_rewards() const
  {
    return at<ActionT>().action.rewards();
  }

  //! @brief Get the spawn npc effect of the action keyed by ActionT.
  //! @return std::optional<SpawnNpcEffect>: the effect, or std::nullopt if the item has no such action or the action has
  //! no npc spawn effect.
  template <typename ActionT>
  [[nodiscard]] auto get_spawn_npc_effect() const
  {
    return at<ActionT>().action.side_effects().spawn_npc;
  }

  //! @brief Get the wear of the action keyed by ActionT ("wear" in items.json).
  //! @return std::optional<ActionWear>: the wear, or std::nullopt if the item has no such action or the action has no wear.
  template <typename ActionT>
  [[nodiscard]] auto get_wear() const
  {
    return at<ActionT>().action.wear();
  }

  //! @brief Add an action keyed by its concrete type. Must be a template: keying by the BaseAction argument's type
  //! would key every action under typeid(BaseAction).
  template <typename ActionT>
  void emplace( const ActionT &action )
  {
    m_actions.emplace( std::type_index( typeid( ActionT ) ), action );
  }

  //! @brief All of the item's actions.
  [[nodiscard]] const ActionMap &actions() const { return m_actions.map(); }

  //! @brief Whether the item carries a Cmp::Inventory::WearLevel, i.e. any of its actions has a "wear" block in items.json.
  bool has_wear() const;

  //! @brief Whether the item wears while it is in the world ("spawn_action.wear" in items.json).
  bool wears_in_world() const;

  //! @brief Time for the item to fully expire while it is in the world. Zero means it does not expire there.
  sf::Time world_expiry() const;

  //! @brief Whether the item wears while it is in the player inventory ("carry_action.wear" in items.json).
  bool wears_in_inventory() const;

  //! @brief Time for the item to fully expire while it is in the player inventory. Zero means it does not expire there.
  sf::Time inventory_expiry() const;

  //! @brief Whether the item only wears in the inventory while it is actively in use (e.g. flute playing, broom flying).
  bool wears_only_when_active() const;

  //! @brief The reward for offering this item at the given kind of altar ("offering_action.reward" in items.json).
  //! @param location The kind of altar the item is offered at.
  //! @return The reward, or std::nullopt if the item can't be offered at that kind of altar.
  std::optional<ActionReward> get_offering_reward( Altar::Kind location ) const;

  //! @brief Whether this item is a grave blood vial (an item key starting kBloodItemPrefix), drunk to restore health.
  //! Blood vials can't be offered at an altar, see Sys::AltarSystem.
  bool is_blood() const;

  //! @brief The health a blood vial restores when drunk ("consume_action.health" in items.json).
  //! @return The health, or 0 if the item is not a blood vial.
  int get_blood_heal() const;

  //! @brief Item key prefix shared by every grave blood vial, e.g. "item.grave.blood.small"
  static constexpr std::string_view kBloodItemPrefix{ "item.grave.blood" };

  //! @brief The npc spawn effect for offering this item at the altar ("side_effects.spawn_npc" in items.json).
  //! @return The reward, or std::nullopt if the item can't be offered.
  std::optional<SpawnNpcEffect> get_offering_npc_spawn_effect() const;

  //! @brief Whether this item can be offered at the altar, i.e. its offering_action has any effect: a non zero stat
  //! delta, a toxidrome, a side effect or a reward.
  bool is_offerable() const;

  //! @brief The item gained when this plant is foraged (empty hand or gloves, see Sys::PlantSystem::forage_plant()), see
  //! "forage_action.reward.item" in items.json. Empty string if none.
  Sys::ItemKey get_forage_output() const;

  //! @brief Damage done to the bow by this item.
  int get_bow_damage() const { return m_damage_to_weapon.bow; }

  //! @brief Damage done to each weapon by this item, see "damage_to_weapon" in items.json.
  const WeaponDamage &damage_to_weapon() const { return m_damage_to_weapon; }

  //! @brief Health points this plant loses to a hit from each weapon, see "damage_from_weapon" in items.json (plants only,
  //! zero for every other item). A weapon doing zero damage can't hurt the plant.
  const WeaponDamage &damage_from_weapon() const { return m_damage_from_weapon; }
  void set_damage_from_weapon( const WeaponDamage &damage ) { m_damage_from_weapon = damage; }

  //! @brief Number of this plant the level generator places per map quadrant, see "spawn_count_per_quadrant" in items.json (plants only,
  //! zero for every other item). Zero means the plant is never generated.
  int spawn_count_per_quadrant() const { return m_spawn_count_per_quadrant; }
  void set_spawn_count_per_quadrant( int count ) { m_spawn_count_per_quadrant = count; }

  //! @brief Seconds this plant burns for once set alight, see "burn_time" in items.json (plants only); negative = forever.
  float burn_time() const { return m_burn_time; }
  void set_burn_time( float seconds ) { m_burn_time = seconds; }

  //! @brief Seconds after catching fire that this plant sets alight the plants of its own type touching it, see
  //! "burn_spread_delay" in items.json (plants only, optional). Unset: its fire doesn't spread.
  std::optional<float> burn_spread_delay() const { return m_burn_spread_delay; }
  void set_burn_spread_delay( std::optional<float> seconds ) { m_burn_spread_delay = seconds; }

  //! @brief Whether the item can be eaten, drunk or neither.
  Consumable consumable_type() const { return m_consumable; }

  //! @brief Whether the item's effects only apply while the player holds Space with it selected, see
  //! "requires_activation" in items.json and Utils::Player::is_item_activated(). Never set on a consumable item.
  bool requires_activation() const { return m_requires_activation; }
  void set_requires_activation( bool requires_activation ) { m_requires_activation = requires_activation; }

  //! @brief Whether the item can be stocked by the shop, see "shop.enabled" in items.json. Defaults to false.
  bool is_shop_item() const { return m_shop; }
  void set_shop_item( bool shop ) { m_shop = shop; }

  //! @brief Whether several of this item stack in one inventory slot, see "stackable" in items.json and
  //! Cmp::Inventory::StackCount. The stack is capped at Cmp::Persist::InventoryStackSize.
  bool is_stackable() const { return m_stackable; }
  void set_stackable( bool stackable ) { m_stackable = stackable; }

  //! @brief Whether this item, dropped as a reward for the player (Events::CreateItemEvent::m_player_reward), is picked
  //! up straight into an empty inventory slot, see "auto_pickup" in items.json.
  bool is_auto_pickup() const { return m_auto_pickup; }
  void set_auto_pickup( bool auto_pickup ) { m_auto_pickup = auto_pickup; }

  //! @brief Whether damage taken by this item (e.g. a plant hit by the shovel or withered by GraveDamp) floats up as a
  //! Cmp::DamagePopup, see "show_damage_text" in items.json. Cmp::Persist::ShowDamageText turns them all off.
  bool shows_damage_text() const { return m_show_damage_text; }
  void set_show_damage_text( bool show_damage_text ) { m_show_damage_text = show_damage_text; }

  //! @brief Whether this item shows its health (or decaying wear) bar on the HUD when damaged, see "show_damage_bar" in
  //! items.json. Cmp::Persist::ShowHealthBar turns them all off.
  bool shows_damage_bar() const { return m_show_damage_bar; }
  void set_show_damage_bar( bool show_damage_bar ) { m_show_damage_bar = show_damage_bar; }

  //! @brief The ability this weapon mod gives the shovel while installed, see "weapon_mod.effect" in items.json and
  //! Cmp::Player::WeaponModSlot. std::nullopt for every other item, and for a mod with no effect.
  std::optional<Player::WeaponModEffect> weapon_mod_effect() const { return m_weapon_mod_effect; }
  void set_weapon_mod_effect( std::optional<Player::WeaponModEffect> effect ) { m_weapon_mod_effect = effect; }

  //! @brief Shop base price, see "shop.base_price" in items.json. The shop price fluctuates +/-20% from this, biased by player luck.
  int get_shop_base_price() const { return m_shop_base_price; }
  void set_shop_base_price( int base_price ) { m_shop_base_price = base_price; }

  //! @brief Whether the item's spawn_action or carry_action damages the player (negative "health" in items.json), i.e.
  //! whether a Cmp::Inventory::StingDamage is added when the item is created.
  bool stings() const;

  //! @brief Item identifier, e.g. "item.shovel". See res/json/sprite_metadata.json.
  Sys::ItemKey item_type;

  //! @brief The associated sprite. Imported from items.json.
  Sys::SpriteKey sprite_type;

  //! @brief The frame of sprite_type to give a new sprite of this item, as set by items.json.
  //! @details sprite.random: a fresh random frame on every call. sprite.index: that frame. Neither: 0.
  //! Call once when creating the item's AnimData; the entity's AnimData then holds the frame (and travels with it, e.g. on
  //! pickup). For an icon redrawn every frame with no entity behind it, use icon_sprite_index() so it doesn't flicker.
  [[nodiscard]] std::size_t sprite_index() const
  {
    if ( m_sprite_random_count == 0 ) return m_sprite_index;
    return static_cast<std::size_t>( RandomInt( 0, static_cast<int>( m_sprite_random_count ) - 1 ).gen() );
  }

  //! @brief A stable frame for icons with no entity behind them (shop, grimoire, altar): sprite.index, else 0.
  [[nodiscard]] std::size_t icon_sprite_index() const { return m_sprite_index; }

  //! @brief The number of frames sprite_index() picks from when items.json sprite.random is set, else 0.
  [[nodiscard]] std::size_t sprite_random_count() const { return m_sprite_random_count; }

private:
  //! @brief items.json sprite.index. See sprite_index().
  std::size_t m_sprite_index{ 0 };

  //! @brief Frame count of sprite_type if items.json sprite.random is set, else 0. See sprite_index().
  std::size_t m_sprite_random_count{ 0 };

  //! @brief The actions and their effects that can be applied to the player. Imported from items.json.
  ActionSet m_actions;

  //! @brief Damage done to each weapon by this item. Imported from items.json.
  WeaponDamage m_damage_to_weapon;

  //! @brief Health points this plant loses to each weapon. Imported from items.json.
  WeaponDamage m_damage_from_weapon;

  //! @brief Number of this plant generated per level. Imported from items.json.
  int m_spawn_count_per_quadrant{ 0 };
  float m_burn_time{ 0.f };
  std::optional<float> m_burn_spread_delay;

  //! @brief Whether the item can be eaten, drunk or neither. Imported from items.json.
  Consumable m_consumable{ Consumable::NONE };

  //! @brief Whether the item's effects only apply while it is activated. Imported from items.json.
  bool m_requires_activation{ false };

  //! @brief Whether the item can be stocked by the shop. Imported from items.json.
  bool m_shop{ false };

  //! @brief Whether several of this item stack in one inventory slot. Imported from items.json.
  bool m_stackable{ false };

  //! @brief Whether a reward drop of this item is picked up straight into an empty slot. Imported from items.json.
  bool m_auto_pickup{ false };

  //! @brief Whether damage taken by this item shows a Cmp::DamagePopup. Imported from items.json.
  bool m_show_damage_text{ true };

  //! @brief Whether this item shows its health/wear bar on the HUD. Imported from items.json.
  bool m_show_damage_bar{ true };

  //! @brief Shop base price, fluctuated +/-20% by luck to get the shop price. Imported from items.json.
  int m_shop_base_price{ 0 };

  //! @brief The weapon mod's ability, if any. Imported from items.json.
  std::optional<Player::WeaponModEffect> m_weapon_mod_effect;
};

} // namespace Game::Cmp

#endif // SRC_COMPONENTS_INVENTORY_WORLDITEM_HPP__
