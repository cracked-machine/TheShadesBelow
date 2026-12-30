#include <Components/AnimData.hpp>
#include <Components/ObstacleCap.hpp>
#include <Components/Position.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Utils/Obstacle.hpp>

#include <entt/entity/registry.hpp>

#include <algorithm>

namespace Game::Utils::Obstacle
{

sf::FloatRect cap_drawn_rect( const sf::FloatRect &cap_pos ) { return { cap_pos.position + Cmp::ObstacleCap::kRenderOffset, cap_pos.size }; }

bool is_under_cap( const entt::registry &reg, const PathFinding::SpatialHashGrid &grid, const sf::FloatRect &rect )
{
  // a cap drawn over `rect` has its Position one cell lower
  const sf::FloatRect cap_positions{ rect.position - Cmp::ObstacleCap::kRenderOffset, rect.size };
  return std::ranges::any_of( grid.query_rect( cap_positions ),
                              [&]( entt::entity e )
                              {
                                if ( not reg.valid( e ) or not reg.all_of<Cmp::AnimData>( e ) ) return false;
                                const auto *cap_cmp = reg.try_get<Cmp::ObstacleCap>( e );
                                const auto *pos_cmp = reg.try_get<Cmp::Position>( e );
                                // query_rect() also returns the buckets just past the rect's edges
                                return cap_cmp and cap_cmp->m_enabled and pos_cmp and cap_drawn_rect( *pos_cmp ).findIntersection( rect );
                              } );
}

bool is_under_cap( const entt::registry &reg, const sf::FloatRect &rect )
{
  for ( auto [cap_entt, cap_cmp, pos_cmp] : reg.view<Cmp::ObstacleCap, Cmp::Position>().each() )
  {
    if ( cap_cmp.m_enabled and reg.all_of<Cmp::AnimData>( cap_entt ) and cap_drawn_rect( pos_cmp ).findIntersection( rect ) ) return true;
  }
  return false;
}

} // namespace Game::Utils::Obstacle
