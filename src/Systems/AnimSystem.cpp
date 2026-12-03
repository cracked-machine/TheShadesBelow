#include <Components/AnimData.hpp>
#include <Components/Direction.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Position.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/AnimSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderSystem.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Optimizations.hpp>
#include <Utils/Player.hpp>
#include <Utils/Profiling.hpp>

#include <SFML/System/Time.hpp>
#include <spdlog/spdlog.h>
#include <stdexcept>

namespace Game::Sys
{

void AnimSystem::update( sf::Time dt )
{

  // once per frame, not per entity: this runs over every animated entity in the level
  const sf::FloatRect view_bounds = Utils::calculate_view_bounds( RenderSystem::get_world_view() );
  auto in_view = [&view_bounds]( const sf::FloatRect &pos ) { return view_bounds.findIntersection( pos ).has_value(); };

  auto anim_view = reg().view<Cmp::AnimData, Cmp::Position>( entt::exclude<Cmp::Npc::NPC> );
  for ( auto [anim_entt, anim_cmp, pos_cmp] : anim_view.each() )
  {
    // cheapest check first: most animated entities (e.g. finished oneshots) are disabled
    if ( not anim_cmp.m_enabled ) continue;
    if ( not in_view( pos_cmp ) ) continue;
    // don't accumulate dt if the player is not moving - fixes initial rapid framerate bug.
    // The flying and hazard-balance wobble sprites are exempt: they keep animating with no movement input.
    if ( anim_cmp.m_sprite_type.contains( "sprite.player" ) and anim_cmp.m_sprite_type != "sprite.player.flying" and
         not anim_cmp.m_sprite_type.contains( "sprite.player.wobble" ) and ( Utils::Player::get_direction( reg() ) == sf::Vector2f( 0, 0 ) ) )
      continue;

    // no per-entity Tracy zone here: thousands of zones per frame cost more than the work they measure
    const auto &ms = Sys::SpriteStore::instance().get( anim_cmp.m_sprite_type );
    update_sequence_frame( anim_cmp, dt, ms, anim_cmp.framerate_override().value_or( ms.framerate() ) );

    // disable oneshot animations at the end of their sequence
    if ( anim_cmp.m_anim_type == Cmp::AnimType::LOOP ) continue;
    if ( anim_cmp.m_current_frame == ms.indices_per_sequence() - 1 )
    {
      SPDLOG_DEBUG( "Deactivating animation: {}", static_cast<int>( anim_entt ) );
      anim_cmp.m_enabled = false;
      if ( anim_cmp.m_anim_type == Cmp::AnimType::ONESHOTRESET ) { anim_cmp.m_current_frame = anim_cmp.m_base_frame; }
    }
  }

  // NPC Movement: only update animation for NPC that are actively pathfinding
  auto pathfinding_npc_view = reg().view<Cmp::Npc::NPC, Cmp::Direction, Cmp::AnimData, Cmp::Position>();
  for ( auto entity : pathfinding_npc_view )
  {
    auto [direction_cmp, anim_cmp, pos_cmp] = pathfinding_npc_view.get<Cmp::Direction, Cmp::AnimData, Cmp::Position>( entity );
    if ( direction_cmp == sf::Vector2f( 0.f, 0.f ) ) continue;
    if ( not in_view( pos_cmp ) ) continue;

    const auto &npc_walk_sequence = Sys::SpriteStore::instance().get( anim_cmp.m_sprite_type );
    update_sequence_frame( anim_cmp, dt, npc_walk_sequence, anim_cmp.framerate_override().value_or( npc_walk_sequence.framerate() ) );
  }
}

void AnimSystem::update_sequence_frame( Cmp::AnimData &anim, sf::Time globalDeltaTime, const Sprites::SpriteSheet &ms, float framerate )
{
  // a zero framerate means the sprite does not animate
  if ( framerate <= 0.f ) return;

  const sf::Time frame_time = sf::seconds( 1.f / framerate );
  anim.m_elapsed_time += globalDeltaTime;

  if ( anim.m_elapsed_time >= frame_time )
  {
    if ( ms.indices_per_sequence() < 1 )
    {
      throw std::runtime_error( "Not enough indices in Sprite '" + ms.type().str() + "': indices_per_sequence == 0" );
    }
    anim.m_current_frame = ( anim.m_current_frame + 1 ) % ms.indices_per_sequence();
    anim.m_elapsed_time -= frame_time;
  }
}

} // namespace Game::Sys