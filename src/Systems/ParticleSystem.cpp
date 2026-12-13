#include <Components/SelectedPosition.hpp>
#include <algorithm>

#include <Components/Inventory/WorldItem.hpp>
#include <Components/Npc/Burryman.hpp>
#include <Components/Particle/BlockParticle.hpp>
#include <Components/Particle/FlameParticleSprite.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Position.hpp>
#include <Components/UUID.hpp>
#include <Components/ZOrderValue.hpp>
#include <Systems/BaseSystem.hpp>
#include <Systems/ParticleSystem.hpp>
#include <Systems/Render/RenderSystem.hpp>
#include <Utils/Optimizations.hpp>

#include <entt/entity/fwd.hpp>
#include <limits>

namespace Game::Sys
{

ParticleSystem::ParticleSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseSystem( reg, window, sound_bank )
{
}

void ParticleSystem::add_to_registry( Cmp::UUID &uuid_cmp, Cmp::Particle::SpriteOwner owner, Cmp::ZOrderValue zorder )
{

  auto entt = reg().create();
  reg().emplace_or_replace<Cmp::Particle::SpriteOwner>( entt, std::move( owner ) );
  reg().emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  reg().emplace_or_replace<Cmp::UUID>( entt, uuid_cmp.data );
  SPDLOG_DEBUG( "Created ParticleSprite {}", static_cast<uint32_t>( entt ) );
}

std::vector<entt::entity> ParticleSystem::add_to_registry( Cmp::Particle::SpriteOwner owner, Cmp::ZOrderValue zorder )
{
  std::vector<entt::entity> entt_list;

  auto entt = reg().create();
  reg().emplace_or_replace<Cmp::Particle::SpriteOwner>( entt, std::move( owner ) );
  reg().emplace_or_replace<Cmp::ZOrderValue>( entt, zorder );
  entt_list.push_back( entt );
  SPDLOG_DEBUG( "Created ParticleSprite {}", static_cast<uint32_t>( entt ) );

  return entt_list;
}

void ParticleSystem::update( sf::Time dt )
{
  // Cap the torch flame zorder to prevent it showing in front of the player sprite.
  float max_flame_zorder = std::numeric_limits<float>::max();
  auto player_view = reg().view<Cmp::Player::Character, Cmp::ZOrderValue>();
  for ( auto player_entt : player_view )
  {
    max_flame_zorder = player_view.get<Cmp::ZOrderValue>( player_entt ).get() - 1.f;
  }

  for ( auto [torch_entt, torch_cmp, torch_pos_cmp, torch_uuid_cmp, torch_zorder_cmp] :
        reg().view<Cmp::WorldItem, Cmp::Position, Cmp::UUID, Cmp::ZOrderValue>().each() )
  {
    if ( not torch_cmp.sprite_type.contains( "torch" ) ) continue;
    for ( auto [ps_entt, ps_owner, ps_uuid_cmp, ps_zorder_cmp] : reg().view<Cmp::Particle::SpriteOwner, Cmp::UUID, Cmp::ZOrderValue>().each() )
    {
      if ( ps_uuid_cmp != torch_uuid_cmp ) continue;
      ps_owner.sprite->set_emitter_position(
          { torch_pos_cmp.getCenter().x, torch_pos_cmp.getCenter().y - Cmp::Particle::FlameParticleSprite::kVerticalOffset } );
      ps_zorder_cmp.set( std::min( torch_zorder_cmp.get() + 1.f, max_flame_zorder ) );
    }
  }

  // a torch carried by the Burryman keeps burning on the small torch drawn round his edge
  for ( auto [burryman_entt, burryman_cmp, burryman_pos_cmp, burryman_zorder_cmp] :
        reg().view<Cmp::Npc::Burryman, Cmp::Position, Cmp::ZOrderValue>().each() )
  {
    const std::size_t count = burryman_cmp.carried.size();
    for ( std::size_t i = 0; i < count; ++i )
    {
      const entt::entity torch_entt = burryman_cmp.carried[i];
      if ( not reg().valid( torch_entt ) ) continue;
      const auto *torch_cmp = reg().try_get<Cmp::WorldItem>( torch_entt );
      const auto *torch_uuid_cmp = reg().try_get<Cmp::UUID>( torch_entt );
      if ( not torch_cmp or not torch_uuid_cmp or not torch_cmp->sprite_type.contains( "torch" ) ) continue;

      const sf::Vector2f torch_centre = burryman_pos_cmp.getCenter() + Cmp::Npc::Burryman::carried_offset( i, count, burryman_pos_cmp.size );
      for ( auto [ps_entt, ps_owner, ps_uuid_cmp, ps_zorder_cmp] : reg().view<Cmp::Particle::SpriteOwner, Cmp::UUID, Cmp::ZOrderValue>().each() )
      {
        if ( ps_uuid_cmp != *torch_uuid_cmp ) continue;
        ps_owner.sprite->set_emitter_position(
            { torch_centre.x,
              torch_centre.y - ( Cmp::Particle::FlameParticleSprite::kVerticalOffset * Cmp::Npc::Burryman::kCarriedScale ) } );
        ps_zorder_cmp.set( std::min( burryman_zorder_cmp.get() + 1.f, max_flame_zorder ) );
      }
    }
  }

  // The first frame after a scene load (or any hitch) arrives with a dt covering the whole stall.
  // Particles are advanced by velocity * dt on the frame they are emitted, so an unclamped step
  // would fling the whole batch far past its normal range.
  const sf::Time kMaxSimulationStep = sf::milliseconds( 50 );
  dt = std::min( dt, kMaxSimulationStep );

  // update all particlesprite simulations
  const auto &world_view = Sys::RenderSystem::get_world_view();
  for ( auto [entt, owner] : reg().view<Cmp::Particle::SpriteOwner>().each() )
  {
    if ( not owner.sprite->is_active() ) continue;

    if ( owner.sprite->get_view_type() == Cmp::Particle::ViewType::WORLD && not Utils::is_visible_in_view( world_view, owner.sprite->get_bounds() ) )
      continue;

    owner.sprite->prewarm();
    owner.sprite->simulate( dt );
    owner.sprite->prune_inactive_expired_particles();
    owner.sprite->deactivate_extinct_particles();
  }
}

void ParticleSystem::check_collsion( const std::vector<std::string> &excl_ps_tag_list )
{
  const auto &world_view = Sys::RenderSystem::get_world_view();

  // Gather visible, not-currently-selected obstacle positions once rather than
  // re-filtering the whole BlockParticle view for every particle sprite below.
  std::vector<sf::FloatRect> visible_obstacles;
  for ( auto [ob_entt, pos_cmp] : reg().view<Cmp::Particle::BlockParticle, Cmp::Position>().each() )
  {
    // If this is the obstacle being currently dug then skip particle collision detection
    if ( reg().any_of<Cmp::SelectedPosition>( ob_entt ) ) continue;
    if ( not Utils::is_visible_in_view( world_view, pos_cmp ) ) continue;
    visible_obstacles.push_back( pos_cmp );
  }
  if ( visible_obstacles.empty() ) return;

  for ( auto [entt, ps_cmp] : reg().view<Cmp::Particle::SpriteOwner>().each() )
  {
    if ( not ps_cmp.sprite->is_active() or not ps_cmp.sprite->collides_with_obstacles() ) continue;
    const sf::FloatRect sprite_bounds = ps_cmp.sprite->get_bounds();
    if ( not Utils::is_visible_in_view( world_view, sprite_bounds ) ) continue;

    bool excluded = std::ranges::any_of( excl_ps_tag_list, [&ps_cmp]( const std::string &tag ) { return ps_cmp.sprite->get_tag() == tag; } );
    if ( excluded ) continue;

    // Only obstacles inside the sprite's maximum extent (see IParticleSprite::get_bounds()) can be hit by its
    // particles, so skip the per-particle test for the rest. Without this, the cost is sprites x obstacles x particles,
    // e.g. a burning cobweb network in a walled crypt.
    for ( const auto &pos_cmp : visible_obstacles )
    {
      if ( not sprite_bounds.findIntersection( pos_cmp ) ) continue;
      ps_cmp.sprite->check_particle_collision( pos_cmp );
    }
  }
}

[[nodiscard]] std::vector<ParticleSystem::entt_ps_pair> ParticleSystem::find( entt::registry &reg, const std::string &tag )
{

  std::vector<entt_ps_pair> particle_sprites;
  for ( auto [entt, owner] : reg.view<Cmp::Particle::SpriteOwner>().each() )
  {
    if ( owner.sprite->get_tag() == tag ) particle_sprites.emplace_back( entt, *owner.sprite );
  }
  return particle_sprites;
}

} // namespace Game::Sys