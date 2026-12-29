#ifndef SRC_FACTORY_PARTICLEFACTORY_HPP__
#define SRC_FACTORY_PARTICLEFACTORY_HPP__

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>
#include <entt/entity/fwd.hpp>
#include <string>

// clang-format off
namespace Game::Cmp { class UUID; class ZOrderValue; }
namespace Game::Cmp::Particle { struct FireballPalette; }
// clang-format on

namespace Game::Factory::Particle
{

//! @brief Spawn the particle effect for an activated crypt altar.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param lifetime_seconds Maximum particle lifetime, in seconds.
//! @param speed Maximum particle speed.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter.
//! @param zorder Draw order relative to other entities.
void add_crypt_altar_ps( entt::registry &reg, const std::string &tag, float lifetime_seconds, float speed, Cmp::UUID &uuid_cmp, sf::Vector2f pos,
                         float zorder );

//! @brief Spawn the particle effect that plays when the player is healed.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param lifetime_seconds Maximum particle lifetime, in seconds.
//! @param speed Maximum particle speed.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter.
//! @param zorder Draw order relative to other entities.
void add_player_healing_ps( entt::registry &reg, const std::string &tag, float lifetime_seconds, float speed, Cmp::UUID &uuid_cmp, sf::Vector2f pos,
                            float zorder );

//! @brief Spawn a gunfire particle burst from a watchman, aimed at the player's current position with a small random spread.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param lifetime_seconds Particle lifetime, in seconds (fixed, not randomised).
//! @param speed Particle speed (fixed, not randomised).
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter (the firing watchman).
//! @param zorder Draw order relative to other entities.
//! @param shot_count Number of shots (particles) in the burst.
void add_watchman_gunfire_ps( entt::registry &reg, const std::string &tag, float lifetime_seconds, float speed, Cmp::UUID &uuid_cmp, sf::Vector2f pos,
                              float zorder, std::size_t shot_count );

//! @brief Spawn a rune particle effect.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param lifetime_seconds Maximum particle lifetime, in seconds.
//! @param speed Maximum particle speed.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter.
//! @param zorder Draw order relative to other entities.
void add_rune_ps( entt::registry &reg, const std::string &tag, float lifetime_seconds, float speed, Cmp::UUID &uuid_cmp, sf::Vector2f pos,
                  float zorder );

//! @brief Spawn a Grave Halo particle effect.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param lifetime_seconds Maximum particle lifetime, in seconds.
//! @param speed Maximum particle speed.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter.
//! @param zorder Draw order relative to other entities.
void add_grave_halo_ps( entt::registry &reg, const std::string &tag, float lifetime_seconds, float speed, Cmp::UUID &uuid_cmp, sf::Vector2f pos,
                        float zorder );

//! @brief Spawn a wormhole particle effect.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param lifetime_seconds Maximum particle lifetime, in seconds.
//! @param speed Maximum particle speed.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter.
//! @param zorder Draw order relative to other entities.
void add_wormhole_ps( entt::registry &reg, const std::string &tag, float lifetime_seconds, float speed, Cmp::UUID &uuid_cmp, sf::Vector2f pos,
                      float zorder );

//! @brief Spawn the debris particle effect for an obstacle being dug up.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param particle_count Number of particles in the sprite.
//! @param lifetime_seconds Maximum particle lifetime, in seconds.
//! @param speed Particle speed (fixed, not randomised).
//! @param size Per-particle dot size.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter (jittered slightly per call).
//! @param zorder Draw order relative to other entities.
void add_obstacledig_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                         Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder );

//! @brief Spawn the debris particle effect for a pot being broken.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param particle_count Number of particles in the sprite.
//! @param lifetime_seconds Maximum particle lifetime, in seconds.
//! @param speed Particle speed (fixed, not randomised).
//! @param size Per-particle dot size.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter (jittered slightly per call).
//! @param zorder Draw order relative to other entities.
void add_pot_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                 Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder );

//! @brief Spawn the debris particle effect for a curse tablet being broken.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param particle_count Number of particles in the sprite.
//! @param lifetime_seconds Maximum particle lifetime, in seconds.
//! @param speed Particle speed (fixed, not randomised).
//! @param size Per-particle dot size.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter (jittered slightly per call).
//! @param zorder Draw order relative to other entities.
void add_cursetablet_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                         Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder );

//! @brief Spawn the copper debris particle effect for a lightning rod worn out by lightning. The debris damages the player on contact.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>, must end with Cmp::Particle::LightningRodParticleSprite::kTagSuffix
//! @param particle_count Number of particles in the sprite.
//! @param lifetime_seconds Maximum particle lifetime, in seconds.
//! @param speed Particle speed (fixed, not randomised).
//! @param size Per-particle dot size.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter (jittered slightly per call).
//! @param zorder Draw order relative to other entities.
void add_lightningrod_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                          Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder );

//! @brief Spawn the shards of a piece of furniture destroyed by lightning. The shards damage the player and NPCs on contact.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>, must end with Cmp::Particle::FurnitureExplosionParticleSprite::kTagSuffix
//! @param particle_count Number of particles in the sprite.
//! @param lifetime_seconds Maximum particle lifetime, in seconds.
//! @param speed Particle speed (fixed, not randomised).
//! @param size Per-particle dot size.
//! @param colour Base shard colour, e.g. the furniture's wood.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter (jittered slightly per call).
//! @param zorder Draw order relative to other entities.
void add_furniture_explosion_ps(
    entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size, sf::Color colour,
    Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder
);

//! @brief Spawn the debris particle effect for an player eating.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param particle_count Number of particles in the sprite.
//! @param lifetime_seconds Maximum particle lifetime, in seconds.
//! @param speed Particle speed (fixed, not randomised).
//! @param size Per-particle dot size.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter (jittered slightly per call).
//! @param facing_direction Direction the player is currently facing; the crumbs are launched around this angle with a small spread.
//! @param zorder Draw order relative to other entities.
void add_eatingcrumbs_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                          Cmp::UUID &uuid_cmp, sf::Vector2f pos, sf::Vector2f facing_direction, float zorder );

//! @brief Spawn the leaf debris particle effect for a plant destroyed by the axe.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param particle_count Number of particles in the sprite.
//! @param lifetime_seconds Maximum particle lifetime, in seconds.
//! @param speed Particle speed (fixed, not randomised).
//! @param size Per-particle dot size.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter.
//! @param zorder Draw order relative to other entities.
void add_plantleaves_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                         Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder );

//! @brief Spawn the twig debris particle effect for a plant destroyed by the axe.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param particle_count Number of particles in the sprite.
//! @param lifetime_seconds Maximum particle lifetime, in seconds.
//! @param speed Particle speed (fixed, not randomised).
//! @param size Per-particle dot size.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter.
//! @param zorder Draw order relative to other entities.
void add_planttwigs_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                        Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder );

//! @brief Spawn the bone debris particle effect for a skeleton killed by the axe.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param particle_count Number of particles in the sprite.
//! @param lifetime_seconds Maximum particle lifetime, in seconds.
//! @param speed Particle speed (fixed, not randomised).
//! @param size Per-particle dot size.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter.
//! @param zorder Draw order relative to other entities.
void add_skelebones_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                        Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder );

//! @brief Create the torn-strands burst played when a cobweb is destroyed (Cmp::Particle::CobwebStrandsParticleSprite):
//! the skeleton bones effect, drawn as 1 pixel lines.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param particle_count Number of particles in the sprite.
//! @param lifetime_seconds Maximum particle lifetime, in seconds.
//! @param speed Particle speed (fixed, not randomised).
//! @param size Half the length of each strand.
//! @param uuid_cmp UUID assigned to the created entity.
//! @param pos World position of the emitter.
//! @param zorder Draw order relative to other entities.
void add_cobwebstrands_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                           Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder );

//! @brief Spawn a lava fireball particle effect: each particle is launched upwards (with a small random spread),
//! travels in a parabola and is destroyed when it falls back to the y position of `pos`.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param particle_count Number of particles in the sprite.
//! @param lifetime_seconds Upper limit on the flight time, in seconds. The particle normally lands before this.
//! @param speed Launch speed (randomised slightly per particle).
//! @param size Per-particle fireball radius, in world units.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter. Its y is also the height the particles land at.
//! @param zorder Draw order relative to other entities.
void add_lava_fireball_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                           Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder );

//! @brief Spawn a single fireball shot from `from` at `to`, in a straight line or (with gravity) an arc that still passes
//! through `to`. It is destroyed when its lifetime expires or it hits something (an obstacle, see
//! Sys::ParticleSystem::check_collsion(), or the player).
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param lifetime_seconds Flight time, in seconds, i.e. its range is lifetime_seconds * speed.
//! @param speed Speed along the line from `from` to `to`, in world units per second.
//! @param gravity Downwards acceleration bending the flight into an arc, in world units/s^2. Zero flies straight.
//! @param size Fireball radius, in world units.
//! @param uuid_cmp UUID assigned to the created entity.
//! @param from World position the fireball is shot from.
//! @param to World position the fireball is aimed at.
//! @param zorder Draw order relative to other entities.
//! @param palette The flame colours, e.g. Cmp::Particle::LavaFireballParticleSprite::kPurplePalette.
void add_aimed_fireball_ps( entt::registry &reg, const std::string &tag, float lifetime_seconds, float speed, float gravity, float size,
                            Cmp::UUID &uuid_cmp, sf::Vector2f from, sf::Vector2f to, float zorder, const Cmp::Particle::FireballPalette &palette );

//! @brief Spawn an ember particle effect: each particle is launched upwards with a random spread, travels
//! in a parabola and is destroyed when it falls back to the y position of `pos`.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param particle_count Number of particles in the sprite.
//! @param lifetime_seconds Upper limit on the flight time, in seconds. The particle normally lands before this.
//! @param speed Launch speed (randomised per particle).
//! @param size Per-particle ember radius, in world units.
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter. Its y is also the height the particles land at.
//! @param zorder Draw order relative to other entities.
void add_ember_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                   Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder );

//! @brief Spawn a flame particle sprite (torch/altar fire).
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param initial_pos Initial position of the emitter. Note this is changed per-frame by ParticleSystem::update()
//! @param zorder Draw order relative to other entities.
//! @param scale Multiplies the flame's sway/rise trajectory (not per-particle dot size). The world view's camera
//! transform magnifies that trajectory relative to the untransformed inventory UI view, so world-space
//! flames currently need a smaller scale than the inventory UI flame to read as the same visual size.
//! @param prewarm Start the flame in its steady state (see IParticleSprite::prewarm()). This simulates a whole particle
//! lifetime in the frame the flame is created, so pass false for flames created in bulk mid-game, e.g. burning plants.
void add_flame( entt::registry &reg, const std::string &tag, Cmp::UUID &uuid_cmp, sf::Vector2f initial_pos, float zorder, float scale,
                float psize = 3.f, float speed = 40.f, float plifetime = 0.5, size_t pcount = 220, bool prewarm = true );

//! @brief Create (or move) a flame particle sprite for a torch currently equipped in the player's inventory,
//! switching it to render in the UI/inventory view instead of the game world.
//! @param reg
void add_flame_for_player_inventory_slot( entt::registry &reg );

//! @brief Create a flame particle sprite for a torch spawned in the game world upon scene creation.
//! @param reg
void add_flame_for_world_items( entt::registry &reg, const std::string &ps_tag );

//! @brief Light a torch world item: add a flame bound to its UUID, so ParticleSystem keeps the flame on it and
//! pickup/drop moves the flame with it. Does nothing for any other item, or one missing its UUID, Position or ZOrderValue.
//! @param reg The registry.
//! @param item_entt The world item entity.
//! @param ps_tag The flame's tag, e.g. kWorldTorchFlameTag. Must contain "torch".
void add_flame_for_world_item( entt::registry &reg, entt::entity item_entt, const std::string &ps_tag );

//! @brief Tag of the flame on a torch put into the world during play, e.g. one dropped from a stack in the inventory.
inline const std::string kWorldTorchFlameTag{ "world.torch.particle.flame" };

//! @brief Destroy every particle sprite bound to the entity's UUID (e.g. a torch's flame). Call before destroying a world
//! item, so its particles aren't left orphaned where it was. Does nothing if the entity has no UUID.
//! @param reg The registry.
//! @param entt The entity about to be destroyed.
void destroy_bound_particles( entt::registry &reg, entt::entity entt );

//! @brief Tag of the screen-space flames created by sync_flames_for_shop_inventory().
//! @note Deliberately does not contain "torch": HudOverlaySystem::render_ui_particles() pins
//! any screen-space "torch" sprite to the player inventory icon.
inline const std::string kShopSlotFlameTag{ "ui.shopslot.particle.flame" };

//! @brief Make the number of screen-space shop flames match the number of torches currently stocked in
//! the shop inventory, creating or destroying flames as needed. Call whenever the shop stock changes.
//! The flames are not bound to a slot or position: ShopOverlaySystem::update()
//! hands one to each torch slot and positions it over the icon each frame.
//! @param reg
void sync_flames_for_shop_inventory( entt::registry &reg );

//! @brief Spawn a smoke particle effect.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter.
//! @param zorder Draw order relative to other entities.
void add_smoke( entt::registry &reg, const std::string &tag, Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder );

//! @brief Spawn a note particle effect.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter.
//! @param zorder Draw order relative to other entities.
void add_notes( entt::registry &reg, const std::string &tag, Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder );

//! @brief Spawn a small pyramid-shaped pile of ash. Particles fall from the apex, staggered over
//! `buildup_seconds` so the pile fills in gradually rather than dropping all at once, and settle
//! permanently inside a triangular cross-section (see AshPileParticleSprite::kFallDistance/kBaseWidth),
//! centred on `emitter_pos`'s x position.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via
//! update_position()). Give this its own UUID rather than reusing another effect's (e.g. a burning
//! plant's), otherwise cleanup code that destroys particle sprites by UUID will delete this pile too.
//! @param emitter_pos World position the ash pile settles around (the pyramid's base); the apex/emitter
//! is placed AshPileParticleSprite::kFallDistance (8px) above this.
//! @param zorder Draw order relative to other entities.
//! @param scale Multiplies the fall/settle trajectory, scaling the overall size of the pyramid.
//! @param psize Per-particle dot size.
//! @param speed Particle fall speed (px/s).
//! @param pcount Number of particles in the sprite.
//! @param buildup_seconds Time window over which particles' fall start times are randomly spread, so
//! the pile builds up over time instead of every particle falling in the same frame.
void add_ashpile( entt::registry &reg, const std::string &tag, Cmp::UUID &uuid_cmp, sf::Vector2f emitter_pos, float zorder, float scale,
                  float psize = 3.f, float speed = 20.f, float buildup_seconds = 4.f );

//! @brief Spawn a shockwave particle effect radiating outward from `pos`.
//! @param reg
//! @param tag <location>.<item>.particle.<sprite>
//! @param uuid_cmp UUID assigned to the created entity, so it can be tracked/updated later (e.g. via update_position()).
//! @param pos World position of the emitter.
//! @param zorder Draw order relative to other entities.
void add_shockwave( entt::registry &reg, const std::string &tag, Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder );

//! @brief Destroy the entities of any particle sprites whose tag contains `search_pattern` and which are no longer active.
//! @param reg
//! @param search_pattern Substring matched against each particle sprite's tag.
void delete_expired_particle_sprites( entt::registry &reg, const std::string &search_pattern );

//! @brief Update the emitter position of every particle sprite whose tag contains `search_pattern`.
//! @param reg
//! @param search_pattern Substring matched against each particle sprite's tag.
//! @param pos
void update_position( entt::registry &reg, const std::string &search_pattern, sf::Vector2f pos );

//! @brief Update the particle sprite position so that it follows `pos`
//! @param reg
//! @param uuid_cmp
//! @param pos
void update_position( entt::registry &reg, Cmp::UUID uuid_cmp, sf::Vector2f pos );

} // namespace Game::Factory::Particle

#endif // SRC_FACTORY_PARTICLEFACTORY_HPP__
