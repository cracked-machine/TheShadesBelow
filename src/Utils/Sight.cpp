#include <Components/AnimData.hpp>
#include <Components/Position.hpp>
#include <Components/University/ObjectiveDoor.hpp>
#include <Components/University/Wall.hpp>
#include <Components/Village/Building.hpp>
#include <Components/Wall.hpp>
#include <Utils/Obstacle.hpp>
#include <Utils/Sight.hpp>

#include <entt/entity/registry.hpp>

namespace Game::Utils::Sight
{

std::vector<sf::FloatRect> collect_blockers( entt::registry &reg )
{
  std::vector<sf::FloatRect> blockers;
  // scene walls, e.g. the village boundary wall
  for ( auto [wall_entt, wall_cmp, wall_pos_cmp] : reg.view<Cmp::Wall, Cmp::Position>().each() )
  {
    blockers.push_back( wall_pos_cmp );
  }
  // village building walls (obstacles made from world tiles, so not Cmp::Wall)
  for ( auto [building_entt, building_cmp] : reg.view<Cmp::Village::Building>().each() )
  {
    for ( auto wall_entt : building_cmp.m_wall_entities )
    {
      if ( not reg.valid( wall_entt ) ) continue;
      if ( const auto *wall_pos_cmp = reg.try_get<Cmp::Position>( wall_entt ) ) blockers.push_back( *wall_pos_cmp );
    }
  }
  // university building walls (obstacles made from world tiles, so not Cmp::Wall)
  for ( auto [wall_entt, wall_pos_cmp] : reg.view<Cmp::University::Wall, Cmp::Position>().each() )
  {
    blockers.push_back( wall_pos_cmp );
  }
  // the university's closed doors
  for ( auto [door_entt, door_cmp, door_pos_cmp] : reg.view<Cmp::University::ObjectiveDoor, Cmp::Position>().each() )
  {
    blockers.push_back( door_pos_cmp );
  }
  return blockers;
}

std::vector<sf::FloatRect> collect_caps( entt::registry &reg )
{
  std::vector<sf::FloatRect> caps;
  for ( auto [building_entt, building_cmp] : reg.view<Cmp::Village::Building>().each() )
  {
    for ( auto cap_entt : building_cmp.m_cap_entities )
    {
      // as VisibilityMaskRenderSystem::set_cap_gaps(): only caps that are still drawn
      if ( not reg.valid( cap_entt ) or not reg.all_of<Cmp::Position, Cmp::AnimData>( cap_entt ) ) continue;
      caps.push_back( Utils::Obstacle::cap_drawn_rect( reg.get<Cmp::Position>( cap_entt ) ) );
    }
  }
  // university wall caps, likewise only those still drawn
  for ( auto [cap_entt, cap_pos_cmp] : reg.view<Cmp::University::WallCap, Cmp::Position>().each() )
  {
    if ( reg.all_of<Cmp::AnimData>( cap_entt ) ) caps.push_back( Utils::Obstacle::cap_drawn_rect( cap_pos_cmp ) );
  }
  return caps;
}

} // namespace Game::Utils::Sight
