#ifndef SRC_SYSTEMS_ALTARSYSTEM_HPP__
#define SRC_SYSTEMS_ALTARSYSTEM_HPP__

#include <Systems/BaseSystem.hpp>
#include <Systems/Stores/StoreKey.hpp>

#include <optional>

// clang-format off
namespace Game::Cmp::Altar { class MultiBlock; }
namespace Game::Cmp { struct ActionReward; struct UUID; }
namespace Game::Events { class PlayerActionEvent; }
// clang-format on

namespace Game::Sys
{

//! @brief Handles altar offerings, granting the player rewards for items offered up.
class AltarSystem : public BaseSystem
{
public:
  //! @brief Construct a new Altar System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  AltarSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Per-frame tidy up of offering animations and the offering cooldown
  void update( sf::Time dt );

private:
  //! @brief Capture Events::PlayerActionEvent::GameActions::ACTIVATE. Calls check_player_altar_offering() for the
  //! altar the player is near.
  void on_player_action( Events::PlayerActionEvent ev );

  //! @brief Make an offering at the altar once its cooldown has passed: the held item if the altar accepts it (see
  //! try_offer_held_item()).
  //! @param altar_entity
  //! @param altar_cmp
  //! @return true if an offering was made, false if there was nothing to offer or the altar refused it
  bool check_player_altar_offering( entt::entity altar_entity, Cmp::Altar::MultiBlock &altar_cmp );

  //! @brief Rewards player for offering various items at the altar
  //! @return true if the held item was offered (consumed), false if there was nothing to offer or the altar refused it
  bool try_offer_held_item( entt::entity altar_entity, Cmp::Altar::MultiBlock &altar_cmp, Cmp::UUID &altar_uuid );

  //! @brief Grant the item's "offering_action.reward" for this altar's location (see items.json), playing its
  //! "offering_action.anim" above the altar. An item with no reward (e.g. one that only spawns an NPC) just plays the anim.
  //! An extra life lights the altar instead of playing the anim.
  //! @return false if this altar won't accept the offering in its current state, so the item must not be consumed
  bool grant_offering_reward( entt::entity altar_entity, Cmp::Altar::MultiBlock &altar_cmp, Cmp::UUID &altar_uuid,
                              const std::optional<Cmp::ActionReward> &reward, const Sys::SpriteKey &anim );

  //! @brief Swap the item for its "offering_action.reward.item" (see items.json), at the player by default, else at the
  //! reward's target. Call once the offering has left the inventory.
  //! @param on_created Optional callback receiving each item dropped in the world, e.g. to bind it to a summoned NPC.
  void offering_for_item( const Cmp::Altar::MultiBlock &altar_cmp, const Cmp::ActionReward &reward,
                          const std::function<void( entt::entity )> &on_created = {} );
  //! @brief Swap the item for its "offering_action.reward.wealth" (see items.json), e.g. jewelry or worn out tools
  void offering_for_wealth( int wealth );
  //! @brief Grant the player Cmp::Player::ToxicImmunity for "offering_action.reward.tick" seconds (see items.json), e.g. St John's Wort
  void offering_for_toxic_immunity( int tick );
  //! @brief Grant the player a Cmp::Player::ExtraLife at the crypt altar: lights the altar, respawn at the crypt start.
  //! @return false if the altar refused the offering, e.g. the player already has an extra life
  bool offering_for_extra_life( entt::entity altar_entity, const Cmp::Altar::MultiBlock &altar_cmp, Cmp::UUID &altar_uuid );
  //! @brief Light the altar: swap to its active sprite, add its centre particles and play the activate sound.
  //! @param particle_tag Factory::Altar::kExtraLifeParticleTag for an extra life (undone by
  //! Factory::Player::remove_player_extra_life()).
  //! @note Does nothing if the altar is already active.
  void activate_altar( entt::entity altar_entity, const Cmp::Altar::MultiBlock &altar_cmp, Cmp::UUID &altar_uuid, const char *particle_tag );
  //! @brief Play the offering's "offering_action.anim" (see items.json) above the altar and start the activation cooldown
  //! @param anim The animation's sprite. If empty no animation plays, but the cooldown still starts.
  void play_offering_anim( const Cmp::Altar::MultiBlock &altar_cmp, const Sys::SpriteKey &anim );
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_ALTARSYSTEM_HPP__
