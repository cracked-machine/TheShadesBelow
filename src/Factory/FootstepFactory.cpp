#include <Components/AbsoluteOffset.hpp>
#include <Components/AbsoluteRotation.hpp>
#include <Components/AnimData.hpp>
#include <Components/Direction.hpp>
#include <Components/FootStepAlpha.hpp>
#include <Components/FootStepTimer.hpp>
#include <Components/Position.hpp>
#include <Components/ZOrderValue.hpp>
#include <Factory/FootstepFactory.hpp>
#include <Utils/Constants.hpp>

#include <entt/entity/registry.hpp>

#include <cstddef>
#include <optional>

namespace Game::Factory::Footstep
{

namespace
{

struct FootstepVariant
{
  std::size_t frame_index_offset;
  bool diagonal;
};

// tileset indices: [0: right] [1: left] [2: down] [3: up]
// diagonal footsteps reuse the cardinal sprite, rotated 45 degrees via AbsoluteRotation
std::optional<FootstepVariant> footstep_variant_for( const sf::Vector2f &dir )
{
  if ( dir == sf::Vector2f( 1.f, 0.f ) ) return FootstepVariant{ .frame_index_offset = 0, .diagonal = false };  // right
  if ( dir == sf::Vector2f( -1.f, 0.f ) ) return FootstepVariant{ .frame_index_offset = 1, .diagonal = false }; // left
  if ( dir == sf::Vector2f( 0.f, 1.f ) ) return FootstepVariant{ .frame_index_offset = 2, .diagonal = false };  // down
  if ( dir == sf::Vector2f( 0.f, -1.f ) ) return FootstepVariant{ .frame_index_offset = 3, .diagonal = false }; // up
  if ( dir == sf::Vector2f( 1.f, 1.f ) ) return FootstepVariant{ .frame_index_offset = 0, .diagonal = true };   // down/right
  if ( dir == sf::Vector2f( -1.f, 1.f ) ) return FootstepVariant{ .frame_index_offset = 2, .diagonal = true };  // down/left
  if ( dir == sf::Vector2f( -1.f, -1.f ) ) return FootstepVariant{ .frame_index_offset = 1, .diagonal = true }; // up/left
  if ( dir == sf::Vector2f( 1.f, -1.f ) ) return FootstepVariant{ .frame_index_offset = 3, .diagonal = true };  // up/right
  return std::nullopt;
}

} // namespace

entt::entity create( entt::registry &reg, const Cmp::Position &pos, const Cmp::Direction &dir, const Sys::SpriteKey &sprite_type )
{
  const auto variant = footstep_variant_for( dir );
  if ( not variant ) return entt::null;

  auto entity = reg.create();
  reg.emplace<Cmp::Direction>( entity, dir );
  reg.emplace<Cmp::FootStepTimer>( entity );
  reg.emplace<Cmp::FootStepAlpha>( entity );
  reg.emplace<Cmp::ZOrderValue>( entity, -8.f ); // footsteps render below player
  // clang-format off
  reg.emplace<Cmp::AnimData>( entity, Cmp::AnimData::Config{
        .sprite_type = sprite_type,
        .frame_index_offset = variant->frame_index_offset,
        .enabled = true
  });
  // clang-format on
  reg.emplace<Cmp::Position>( entity, pos.position, pos.size );

  // diagonal footsteps reuse the cardinal sprite, rotated via AbsoluteRotation
  if ( variant->diagonal )
  {
    reg.emplace<Cmp::AbsoluteRotation>( entity, 45.f );
    reg.emplace<Cmp::AbsoluteOffset>( entity, Constants::kGridSizePx.x / 2.f, Constants::kGridSizePx.y / 2.f );
  }
  return entity;
}

} // namespace Game::Factory::Footstep
