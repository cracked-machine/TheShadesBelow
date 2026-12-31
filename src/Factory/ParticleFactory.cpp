#include <Components/Inventory/PlayerInventorySlot.hpp>
#include <Components/Inventory/WorldItem.hpp>
#include <Components/Particle/AshPileParticleSprite.hpp>
#include <Components/Particle/CryptAltarParticleSprite.hpp>
#include <Components/Particle/CurseTabletParticleSprite.hpp>
#include <Components/Particle/EatingCrumbsParticleSprite.hpp>
#include <Components/Particle/EmberParticleSprite.hpp>
#include <Components/Particle/FlameParticleSprite.hpp>
#include <Components/Particle/FurnitureExplosionParticleSprite.hpp>
#include <Components/Particle/GraveHaloParticleSprite.hpp>
#include <Components/Particle/LavaFireballParticleSprite.hpp>
#include <Components/Particle/LightningRodParticleSprite.hpp>
#include <Components/Particle/NoteParticleSprite.hpp>
#include <Components/Particle/ObstacleDigParticleSprite.hpp>
#include <Components/Particle/PlantLeavesParticleSprite.hpp>
#include <Components/Particle/PlantTwigsParticleSprite.hpp>
#include <Components/Particle/PlayerHealingParticleSprite.hpp>
#include <Components/Particle/PotParticleSprite.hpp>
#include <Components/Particle/RuneParticleSprite.hpp>
#include <Components/Particle/ShockWave.hpp>
#include <Components/Particle/CobwebStrandsParticleSprite.hpp>
#include <Components/Particle/SkeleBonesParticleSprite.hpp>
#include <Components/Particle/Smoke.hpp>
#include <Components/Particle/SpriteOwner.hpp>
#include <Components/Particle/WatchmanGunfireParticleSprite.hpp>
#include <Components/Particle/WormholeParticleSprite.hpp>
#include <Components/Persistent/NpcShockwaveSpeed.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/Shop/Inventory.hpp>
#include <Components/UUID.hpp>
#include <Components/ZOrderValue.hpp>
#include <Factory/ParticleFactory.hpp>
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Utils/Maths.hpp>
#include <Utils/Player.hpp>

#include <algorithm>
#include <vector>
#include <entt/entity/fwd.hpp>

namespace Game::Factory::Particle
{

void add_crypt_altar_ps( entt::registry &reg, const std::string &tag, float lifetime_seconds, float speed, Cmp::UUID &uuid_cmp, sf::Vector2f pos,
                         float zorder )
{
  auto ps = Cmp::Particle::CryptAltarParticleSprite( 1000 );
  ps.set_tag( tag );
  ps.set_prewarm( true );
  ps.set_emitter_position( pos );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( 1.f, speed ) );
  ps.set_angle( std::uniform_real_distribution<float>( 1.f, 360.f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>( entt,
                                                      Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::CryptAltarParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created flame ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_player_healing_ps( entt::registry &reg, const std::string &tag, float lifetime_seconds, float speed, Cmp::UUID &uuid_cmp, sf::Vector2f pos,
                            float zorder )
{
  auto ps = Cmp::Particle::PlayerHealingParticleSprite( 100 );
  ps.set_tag( tag );
  ps.set_prewarm( true );
  ps.set_emitter_position( pos );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( 1.f, speed ) );
  ps.set_angle( std::uniform_real_distribution<float>( 1.f, 360.f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>(
      entt, Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::PlayerHealingParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created flame ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_watchman_gunfire_ps( entt::registry &reg, const std::string &tag, float lifetime_seconds, float speed, Cmp::UUID &uuid_cmp, sf::Vector2f pos,
                              float zorder, std::size_t shot_count )
{
  auto ps = Cmp::Particle::WatchmanGunfireParticleSprite( shot_count );
  ps.set_tag( tag );
  ps.set_generations( 1 );
  ps.set_emitter_position( pos );
  ps.set_lifetime_ms(
      std::uniform_int_distribution<int>( sf::seconds( lifetime_seconds ).asMilliseconds(), sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( speed, speed ) );

  // aim the gunfire at the player, with a small random spread rather than a full 360-degree burst
  // guard against a zero-length vector (player and watchman occupying the same point, e.g. after a
  // knockback), which would otherwise trip SFML's Vector2::angle() assertion
  const sf::Vector2f direction = Utils::Player::get_position( reg ).getCenter() - pos;
  const float base_angle_degrees = Utils::Maths::angle( direction ).value_or( sf::Angle::Zero ).asDegrees();
  constexpr float kSpreadDegrees = 16.f;
  ps.set_angle( std::uniform_real_distribution<float>( base_angle_degrees - kSpreadDegrees, base_angle_degrees + kSpreadDegrees ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>(
      entt, Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::WatchmanGunfireParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created gunfire ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_rune_ps( entt::registry &reg, const std::string &tag, float lifetime_seconds, float speed, Cmp::UUID &uuid_cmp, sf::Vector2f pos,
                  float zorder )
{
  auto ps = Cmp::Particle::RuneParticleSprite( 1000 );
  ps.set_tag( tag );
  ps.set_prewarm( true );
  ps.set_emitter_position( pos );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( 1.f, speed ) );
  ps.set_angle( std::uniform_real_distribution<float>( 1.f, 360.f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>( entt, Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::RuneParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created rune ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_grave_halo_ps( entt::registry &reg, const std::string &tag, float lifetime_seconds, float speed, Cmp::UUID &uuid_cmp, sf::Vector2f pos,
                        float zorder )
{
  auto ps = Cmp::Particle::GraveHaloParticleSprite( 1000 );
  ps.set_tag( tag );
  ps.set_prewarm( true );
  ps.set_emitter_position( pos );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( 1.f, speed ) );
  ps.set_angle( std::uniform_real_distribution<float>( 1.f, 360.f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>( entt,
                                                      Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::GraveHaloParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created rune ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_wormhole_ps( entt::registry &reg, const std::string &tag, float lifetime_seconds, float speed, Cmp::UUID &uuid_cmp, sf::Vector2f pos,
                      float zorder )
{
  auto ps = Cmp::Particle::WormholeParticleSprite( 1000 );
  ps.set_tag( tag );
  ps.set_prewarm( true );
  ps.set_emitter_position( pos );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( 1.f, speed ) );
  ps.set_angle( std::uniform_real_distribution<float>( 1.f, 360.f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>( entt,
                                                      Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::WormholeParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created wormhole ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_obstacledig_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                         Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder )
{
  auto ps = Cmp::Particle::ObstacleDigParticleSprite( particle_count );
  ps.set_tag( tag );
  ps.set_generations( 1 );
  ps.set_particle_size_range( std::uniform_real_distribution<float>( size, size ) );
  ps.set_emitter_position( { pos.x + Cmp::RandomFloat( 4.f, 12.f ).gen(), pos.y + Cmp::RandomFloat( 4.f, 12.f ).gen() } );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( speed, speed ) );
  ps.set_angle( std::uniform_real_distribution<float>( 1.f, 360.f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>(
      entt, Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::ObstacleDigParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created obstacle ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_pot_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                 Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder )
{
  auto ps = Cmp::Particle::PotParticleSprite( particle_count );
  ps.set_tag( tag );
  ps.set_generations( 1 );
  ps.set_particle_size_range( std::uniform_real_distribution<float>( size, size ) );
  ps.set_emitter_position( { pos.x + Cmp::RandomFloat( 4.f, 12.f ).gen(), pos.y + Cmp::RandomFloat( 4.f, 12.f ).gen() } );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( speed, speed ) );
  ps.set_angle( std::uniform_real_distribution<float>( 1.f, 360.f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>( entt, Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::PotParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created pot ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_cursetablet_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                         Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder )
{
  auto ps = Cmp::Particle::CurseTabletParticleSprite( particle_count );
  ps.set_tag( tag );
  ps.set_generations( 1 );
  ps.set_particle_size_range( std::uniform_real_distribution<float>( size, size ) );
  ps.set_emitter_position( { pos.x + Cmp::RandomFloat( 4.f, 12.f ).gen(), pos.y + Cmp::RandomFloat( 4.f, 12.f ).gen() } );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( speed, speed ) );
  ps.set_angle( std::uniform_real_distribution<float>( 1.f, 360.f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>(
      entt, Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::CurseTabletParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created curse tablet ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_lightningrod_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                          Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder )
{
  auto ps = Cmp::Particle::LightningRodParticleSprite( particle_count );
  ps.set_tag( tag );
  ps.set_generations( 1 );
  ps.set_particle_size_range( std::uniform_real_distribution<float>( size, size ) );
  ps.set_emitter_position( { pos.x + Cmp::RandomFloat( 4.f, 12.f ).gen(), pos.y + Cmp::RandomFloat( 4.f, 12.f ).gen() } );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( speed, speed ) );
  ps.set_angle( std::uniform_real_distribution<float>( 1.f, 360.f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>(
      entt, Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::LightningRodParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created lightning rod ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_furniture_explosion_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed,
                                 float size, sf::Color colour, Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder )
{
  auto ps = Cmp::Particle::FurnitureExplosionParticleSprite( particle_count, colour );
  ps.set_tag( tag );
  ps.set_generations( 1 );
  ps.set_particle_size_range( std::uniform_real_distribution<float>( size, size ) );
  ps.set_emitter_position( { pos.x + Cmp::RandomFloat( 4.f, 12.f ).gen(), pos.y + Cmp::RandomFloat( 4.f, 12.f ).gen() } );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( speed, speed ) );
  ps.set_angle( std::uniform_real_distribution<float>( 1.f, 360.f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>(
      entt, Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::FurnitureExplosionParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created furniture explosion ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_eatingcrumbs_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                          Cmp::UUID &uuid_cmp, sf::Vector2f pos, sf::Vector2f facing_direction, float zorder )
{
  auto ps = Cmp::Particle::EatingCrumbsParticleSprite( particle_count );
  ps.set_tag( tag );
  ps.set_generations( 1 );
  ps.set_particle_size_range( std::uniform_real_distribution<float>( size, size ) );
  ps.set_emitter_position( pos );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( speed, speed ) );

  // scatter the crumbs in the direction the player is facing, with a spread rather than a full 360-degree burst
  const float base_angle_degrees = Utils::Maths::angle( facing_direction ).value_or( sf::Angle::Zero ).asDegrees();
  constexpr float kSpreadDegrees = 90.f;
  ps.set_angle( std::uniform_real_distribution<float>( base_angle_degrees - kSpreadDegrees, base_angle_degrees + kSpreadDegrees ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>(
      entt, Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::EatingCrumbsParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created EatingCrumbsParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_plantleaves_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                         Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder )
{
  auto ps = Cmp::Particle::PlantLeavesParticleSprite( particle_count );
  ps.set_tag( tag );
  ps.set_generations( 1 );
  ps.set_particle_size_range( std::uniform_real_distribution<float>( size, size ) );
  ps.set_emitter_position( { pos.x, pos.y } );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( speed, speed ) );
  ps.set_angle( std::uniform_real_distribution<float>( 1.f, 360.f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>(
      entt, Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::PlantLeavesParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created obstacle ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_planttwigs_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                        Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder )
{
  auto ps = Cmp::Particle::PlantTwigsParticleSprite( particle_count );
  ps.set_tag( tag );
  ps.set_generations( 1 );
  ps.set_particle_size_range( std::uniform_real_distribution<float>( size, size ) );
  ps.set_emitter_position( { pos.x, pos.y } );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( speed, speed ) );
  ps.set_angle( std::uniform_real_distribution<float>( 1.f, 360.f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>( entt,
                                                      Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::PlantTwigsParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created obstacle ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_skelebones_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                        Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder )
{
  auto ps = Cmp::Particle::SkeleBonesParticleSprite( particle_count );
  ps.set_tag( tag );
  ps.set_generations( 1 );
  ps.set_particle_size_range( std::uniform_real_distribution<float>( size, size ) );
  ps.set_emitter_position( { pos.x, pos.y } );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( speed, speed ) );
  ps.set_angle( std::uniform_real_distribution<float>( 1.f, 360.f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>( entt,
                                                      Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::SkeleBonesParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created obstacle ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_cobwebstrands_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                           Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder )
{
  auto ps = Cmp::Particle::CobwebStrandsParticleSprite( particle_count );
  ps.set_tag( tag );
  ps.set_generations( 1 );
  ps.set_particle_size_range( std::uniform_real_distribution<float>( size, size ) );
  ps.set_emitter_position( { pos.x, pos.y } );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( lifetime_seconds ).asMilliseconds() ) );
  ps.set_speed( std::uniform_real_distribution<float>( speed, speed ) );
  ps.set_angle( std::uniform_real_distribution<float>( 1.f, 360.f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>( entt,
                                                      Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::CobwebStrandsParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
}

void add_lava_fireball_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                           Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder )
{
  auto ps = Cmp::Particle::LavaFireballParticleSprite( particle_count );
  ps.set_tag( tag );
  ps.set_generations( 1 );
  ps.set_particle_size_range( std::uniform_real_distribution<float>( size, size ) );
  ps.set_emitter_position( pos );
  // only an upper limit: the particle is killed when it lands back at the emitter height
  ps.set_lifetime_ms( sf::seconds( lifetime_seconds ) );
  ps.set_speed( std::uniform_real_distribution<float>( speed * 0.85f, speed * 1.15f ) );

  // launch upwards (negative y), with a spread so each fireball arcs off to one side
  constexpr float kUpDegrees = -90.f;
  constexpr float kSpreadDegrees = 20.f;
  ps.set_angle( std::uniform_real_distribution<float>( kUpDegrees - kSpreadDegrees, kUpDegrees + kSpreadDegrees ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>(
      entt, Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::LavaFireballParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created lava fireball ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_aimed_fireball_ps( entt::registry &reg, const std::string &tag, float lifetime_seconds, float speed, float gravity, float size,
                            Cmp::UUID &uuid_cmp, sf::Vector2f from, sf::Vector2f to, float zorder, const Cmp::Particle::FireballPalette &palette )
{
  auto ps = Cmp::Particle::LavaFireballParticleSprite( 1 );
  ps.set_tag( tag );
  ps.set_generations( 1 );
  ps.set_particle_size_range( std::uniform_real_distribution<float>( size, size ) );
  ps.set_emitter_position( from );
  ps.set_lifetime_ms( sf::seconds( lifetime_seconds ) );
  // reach the target after the same flight time as a straight shot at `speed`, launched upwards just enough that gravity
  // brings it back down onto the target: v0 = d / t - g * t / 2
  const sf::Vector2f direction = to - from;
  const float flight_time = speed > 0.f ? direction.length() / speed : 0.f;
  sf::Vector2f launch_velocity = direction;
  if ( flight_time > 0.f ) { launch_velocity = ( direction / flight_time ) - sf::Vector2f( 0.f, gravity * flight_time / 2.f ); }
  ps.set_speed( launch_velocity.length() );
  ps.set_angle( launch_velocity == sf::Vector2f{} ? 0.f : launch_velocity.angle().asDegrees() );
  ps.set_gravity( gravity );
  ps.set_land_at_emitter( false );
  ps.set_palette( palette );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>(
      entt, Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::LavaFireballParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created aimed fireball ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_ember_ps( entt::registry &reg, const std::string &tag, int particle_count, float lifetime_seconds, float speed, float size,
                   Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder )
{
  auto ps = Cmp::Particle::EmberParticleSprite( particle_count );
  ps.set_tag( tag );
  ps.set_generations( 1 );
  ps.set_particle_size_range( std::uniform_real_distribution<float>( size, size ) );
  ps.set_emitter_position( pos );
  // only an upper limit: the particle is killed when it lands back at the emitter height
  ps.set_lifetime_ms( sf::seconds( lifetime_seconds ) );
  ps.set_speed( std::uniform_real_distribution<float>( speed * 0.8f, speed * 1.15f ) );

  // launch upwards (negative y), with a spread so the embers scatter to both sides of the emitter.
  // Keep the spread fairly tight: a flatter launch trades height for sideways distance.
  constexpr float kUpDegrees = -90.f;
  constexpr float kSpreadDegrees = 25.f;
  ps.set_angle( std::uniform_real_distribution<float>( kUpDegrees - kSpreadDegrees, kUpDegrees + kSpreadDegrees ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>( entt,
                                                      Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::EmberParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created ember ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_flame_for_player_inventory_slot( entt::registry &reg )
{
  // Add a flame ParticleSprite for a torch in the player inventory
  for ( auto [inventory_entt, inventory_cmp, inventory_uuid_cmp] : reg.view<Cmp::PlayerInventorySlot, Cmp::UUID>().each() )
  {
    if ( inventory_cmp.empty() or inventory_cmp.m_item->item_type != "item.torch" ) continue;

    Factory::Particle::add_flame( reg, "ui.torch.particle.flame", inventory_uuid_cmp, Utils::Player::get_position( reg ).getCenter(), 50000,
                                  Cmp::Particle::kUiScalePreset );
    SPDLOG_DEBUG( "add_flame_for_player_inventory_slot: created flame for torch uuid {}", inventory_uuid_cmp.str() );

    for ( auto [ps_entt, ps_owner, ps_uuid_cmp] : reg.view<Cmp::Particle::SpriteOwner, Cmp::UUID>().each() )
    {
      if ( ps_uuid_cmp != inventory_uuid_cmp ) continue;

      // Move the ParticleSprite to the UI view. Any particle sprites should be fully cleared
      // otherwise we get particle effects in strange places during the transition frame.
      // The emitter position is set by HudOverlaySystem using the UiLayout object.
      ps_owner.sprite->clear();
      ps_owner.sprite->set_view_type( Cmp::Particle::ViewType::SCREEN );
    }
  }
}

void add_flame_for_world_items( entt::registry &reg, const std::string &ps_tag )
{
  // add flame particle sprites for any torch items in the new game world. Collected first, as adding a flame modifies
  // the registry while the view is iterated
  std::vector<entt::entity> torch_entts;
  for ( auto [worlditem_entt, worlditem_cmp] : reg.view<Cmp::WorldItem>().each() )
  {
    if ( worlditem_cmp.item_type == "item.torch" ) torch_entts.push_back( worlditem_entt );
  }
  for ( auto torch_entt : torch_entts )
  {
    add_flame_for_world_item( reg, torch_entt, ps_tag );
  }
}

void add_flame_for_world_item( entt::registry &reg, entt::entity item_entt, const std::string &ps_tag )
{
  const auto *world_item_cmp = reg.try_get<Cmp::WorldItem>( item_entt );
  if ( not world_item_cmp or world_item_cmp->item_type != "item.torch" ) return;
  auto *uuid_cmp = reg.try_get<Cmp::UUID>( item_entt );
  const auto *pos_cmp = reg.try_get<Cmp::Position>( item_entt );
  const auto *zorder_cmp = reg.try_get<Cmp::ZOrderValue>( item_entt );
  if ( not uuid_cmp or not pos_cmp or not zorder_cmp ) return;
  // take the flame zorder from the torch (not the player) so the flame always draws just above its own torch
  add_flame( reg, ps_tag, *uuid_cmp, { pos_cmp->getCenter().x, pos_cmp->getCenter().y - Cmp::Particle::FlameParticleSprite::kVerticalOffset },
             zorder_cmp->get() + 1.f, Cmp::Particle::kWorldScalePreset );
}

void destroy_bound_particles( entt::registry &reg, entt::entity entt )
{
  const auto *uuid_cmp = reg.try_get<Cmp::UUID>( entt );
  if ( not uuid_cmp ) return;
  // collected first, so the particle view is not modified while it is iterated
  std::vector<entt::entity> particle_entts;
  for ( auto [ps_entt, ps_owner, ps_uuid_cmp] : reg.view<Cmp::Particle::SpriteOwner, Cmp::UUID>().each() )
  {
    if ( ps_entt != entt and ps_uuid_cmp == *uuid_cmp ) particle_entts.push_back( ps_entt );
  }
  reg.destroy( particle_entts.begin(), particle_entts.end() );
}

void sync_flames_for_shop_inventory( entt::registry &reg )
{
  std::ptrdiff_t missing = 0;
  for ( auto [inventory_entt, inventory_cmp] : reg.view<Cmp::Shop::Inventory>().each() )
  {
    missing += std::ranges::count( inventory_cmp.m_slots, "item.torch", []( const auto &slot ) { return slot.first; } );
  }

  // existing flames are reused; destroy any that no longer have a torch to sit on
  for ( auto [ps_entt, ps_owner] : reg.view<Cmp::Particle::SpriteOwner>().each() )
  {
    if ( ps_owner.sprite->get_tag() != kShopSlotFlameTag ) continue;
    if ( --missing < 0 ) reg.destroy( ps_entt );
  }

  for ( ; missing > 0; --missing )
  {
    auto uuid_cmp = Cmp::UUID::generate();
    Factory::Particle::add_flame( reg, kShopSlotFlameTag, uuid_cmp, { 0.f, 0.f }, 50000, Cmp::Particle::kUiScalePreset );
  }

  for ( auto [ps_entt, ps_owner] : reg.view<Cmp::Particle::SpriteOwner>().each() )
  {
    if ( ps_owner.sprite->get_tag() != kShopSlotFlameTag ) continue;
    if ( ps_owner.sprite->get_view_type() == Cmp::Particle::ViewType::SCREEN ) continue;
    // The emitter position is set by ShopOverlaySystem using the UiLayout object.
    ps_owner.sprite->clear();
    ps_owner.sprite->set_view_type( Cmp::Particle::ViewType::SCREEN );
  }
}

void add_flame( entt::registry &reg, const std::string &tag, Cmp::UUID &uuid_cmp, sf::Vector2f initial_pos, float zorder, float scale, float psize,
                float pspeed, float plifetime, size_t pcount, bool prewarm )
{

  auto ps = Cmp::Particle::FlameParticleSprite( pcount );
  ps.set_tag( tag );
  ps.set_prewarm( prewarm );
  ps.set_emitter_position( initial_pos );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( plifetime ).asMilliseconds() ) );
  // spread speed per-particle rather than a single fixed value: particles that emit together would
  // otherwise rise in perfect lock-step, reading as a rigid band travelling up the flame
  ps.set_speed( std::uniform_real_distribution<float>( pspeed * 0.7f, pspeed * 1.3f ) );
  ps.set_phase( std::uniform_real_distribution( 0.f, 2.f * std::numbers::pi_v<float> ) );
  ps.set_freq( std::uniform_real_distribution( 0.3f, 0.8f ) );
  ps.set_scale( scale );
  ps.set_particle_size_range( std::uniform_real_distribution<float>( psize, psize ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>( entt,
                                                      Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::FlameParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created flame ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_smoke( entt::registry &reg, const std::string &tag, Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder )
{
  auto ps = Cmp::Particle::Smoke( 100 );
  ps.set_tag( tag );
  ps.set_generations( 7 );
  ps.set_emitter_position( pos );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( 0.5 ).asMilliseconds() ) );
  ps.set_speed( 20.f );
  ps.set_phase( std::uniform_real_distribution( 0.f, 2.f * std::numbers::pi_v<float> ) );
  ps.set_freq( std::uniform_real_distribution( 0.3f, 0.8f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>( entt, Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::Smoke>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created smoke ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_notes( entt::registry &reg, const std::string &tag, Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder )
{
  auto ps = Cmp::Particle::NoteParticleSprite( 4 );
  ps.set_tag( tag );
  // 0 = never auto-stop; notes keep respawning forever
  ps.set_generations( 0 );
  ps.set_emitter_position( pos );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 1200, 2200 ) );
  // notes leave the emitter one at a time, each once the previous one is this far away
  ps.set_min_particle_spacing( 10.f );
  // spread speed per-particle so notes rising together don't travel in lock-step
  constexpr float pspeed = 25.f;
  ps.set_speed( std::uniform_real_distribution<float>( pspeed * 0.7f, pspeed * 1.f ) );
  ps.set_phase( std::uniform_real_distribution( 0.f, 2.f * std::numbers::pi_v<float> ) );
  ps.set_freq( std::uniform_real_distribution( 0.3f, 0.8f ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>( entt, Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::NoteParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created smoke ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_ashpile( entt::registry &reg, const std::string &tag, Cmp::UUID &uuid_cmp, sf::Vector2f emitter_pos, float zorder, float scale, float psize,
                  float speed, float buildup_seconds )
{
  auto ps = Cmp::Particle::AshPileParticleSprite();
  ps.set_tag( tag );
  // the ash settles around emitter_pos (the pyramid's base); the apex — this sprite's emitter — sits
  // above it by the fall distance
  ps.set_emitter_position( emitter_pos );

  // Seed the particle
  ps.set_lifetime_ms( sf::seconds( 1'000'000.f ) );
  ps.set_speed( speed );
  // spreads each particle's fall start time across buildup_seconds, so the pile fills in gradually
  ps.set_phase( std::uniform_real_distribution<float>( 0.f, buildup_seconds ) );
  ps.set_scale( scale );
  ps.set_particle_size_range( std::uniform_real_distribution<float>( psize, psize ) );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>( entt,
                                                      Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::AshPileParticleSprite>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created ashpile ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void add_shockwave( entt::registry &reg, const std::string &tag, Cmp::UUID &uuid_cmp, sf::Vector2f pos, float zorder )
{
  // don't set the angle here, the particles are assigned an angle in the ShockWave() constructor
  auto ps = Cmp::Particle::ShockWave( 1000 );
  ps.set_tag( tag );
  ps.set_generations( 1 );
  ps.set_emitter_position( pos );
  ps.set_lifetime_ms( std::uniform_int_distribution<int>( 0, sf::seconds( 1 ).asMilliseconds() ) );
  ps.set_speed( Sys::PersistSystem::get<Cmp::Persist::NpcShockwaveSpeed>( reg ).get_value() );

  auto entt = reg.create();
  reg.emplace_or_replace<Cmp::Particle::SpriteOwner>( entt, Cmp::Particle::SpriteOwner( std::make_unique<Cmp::Particle::ShockWave>( ps ) ) );
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg.emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created shockwave ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

void delete_expired_particle_sprites( entt::registry &reg, const std::string &search_pattern )
{
  // remove the particle sprite once it has stopped
  for ( auto [ps_entt, ps_cmp] : reg.view<Cmp::Particle::SpriteOwner>().each() )
  {
    if ( not ps_cmp.sprite->get_tag().contains( search_pattern ) ) continue;
    if ( ps_cmp.sprite->is_active() ) continue;
    if ( not reg.valid( ps_entt ) ) continue;
    reg.destroy( ps_entt );
  }
}

void update_position( entt::registry &reg, const std::string &search_pattern, sf::Vector2f pos )
{
  // update the position so that it follows player
  for ( auto [smoke_entt, smoke_ps_cmp] : reg.view<Cmp::Particle::SpriteOwner>().each() )
  {
    if ( not smoke_ps_cmp.sprite->get_tag().contains( search_pattern ) ) continue;
    smoke_ps_cmp.sprite->set_emitter_position( pos );
  }
}

void update_position( entt::registry &reg, Cmp::UUID uuid_cmp, sf::Vector2f pos )
{
  for ( auto [ps_entt, ps_cmp, ps_uuid_cmp] : reg.view<Cmp::Particle::SpriteOwner, Cmp::UUID>().each() )
  {
    if ( ps_uuid_cmp != uuid_cmp ) continue;
    ps_cmp.sprite->set_emitter_position( pos );
  }
}

} // namespace Game::Factory::Particle