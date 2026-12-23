#include <Audio/SoundBank.hpp>
#include <Components/DamagePopup.hpp>
#include <Components/Direction.hpp>
#include <Components/LerpPosition.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Npc/Watchman.hpp>
#include <Components/Npc/WatchmanSearchlight.hpp>
#include <Components/Persistent/ShowDamageText.hpp>
#include <Components/Persistent/UniversityDoorKnockWear.hpp>
#include <Components/Position.hpp>
#include <Components/University/ObjectiveDoor.hpp>
#include <Components/University/RoomDoor.hpp>
#include <Components/University/WearLevel.hpp>
#include <Events/PlayerActionEvent.hpp>
#include <Events/UpdatePlayerPositionEvent.hpp>
#include <Factory/UniversityDoorFactory.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderSystem.hpp>
#include <Systems/UniversityRoomDoorSystem.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <tuple>
#include <vector>

namespace Game::Sys
{

UniversityRoomDoorSystem::UniversityRoomDoorSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseSystem( reg, window, sound_bank )
{
  std::ignore = get_systems_event_queue().sink<Events::PlayerActionEvent>().connect<&UniversityRoomDoorSystem::on_player_action>( this );
}

void UniversityRoomDoorSystem::init(
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &reserved_sm
)
{
  m_npc_navmesh = npc_navmesh;
  m_reserved_sm = reserved_sm;
}

entt::entity UniversityRoomDoorSystem::clickable_door( entt::registry &reg, const sf::RenderWindow &window )
{
  const sf::FloatRect mouse_bounds = Utils::get_mouse_bounds_in_gameview( window, RenderSystem::get_world_view() );
  for ( auto [door_entt, door_cmp, door_pos_cmp] : reg.view<Cmp::University::RoomDoor, Cmp::Position>().each() )
  {
    if ( mouse_bounds.findIntersection( door_pos_cmp ) and Utils::Player::is_player_near( reg, door_pos_cmp ) ) return door_entt;
  }
  return entt::null;
}

void UniversityRoomDoorSystem::on_player_action( const Events::PlayerActionEvent &event )
{
  if ( event.action != Events::PlayerActionEvent::GameActions::TOGGLE_DOOR ) return;
  const entt::entity door_entt = clickable_door( reg(), m_window );
  if ( door_entt == entt::null ) return;
  const auto &door_cmp = reg().get<Cmp::University::RoomDoor>( door_entt );
  const Cmp::Position door_pos_cmp = reg().get<Cmp::Position>( door_entt );
  const Cmp::Position player_pos_cmp = Utils::Player::get_position( reg() );
  const sf::Vector2f player_centre = player_pos_cmp.getCenter();

  if ( door_cmp.open )
  {
    // never shut on anyone standing in the doorway
    const sf::FloatRect inset( door_pos_cmp.position + sf::Vector2f{ 1.f, 1.f }, door_pos_cmp.size - sf::Vector2f{ 2.f, 2.f } );
    for ( auto [npc_entt, npc_cmp, npc_pos_cmp] : reg().view<Cmp::Npc::NPC, Cmp::Position>().each() )
    {
      if ( npc_pos_cmp.findIntersection( inset ) ) return;
    }
    if ( player_pos_cmp.findIntersection( inset ) )
    {
      // only half in the doorway (the player moves freely, not cell by cell): step back out of it first, on the side
      // they are on, so the closed door can't trap them
      if ( door_pos_cmp.contains( player_centre ) ) return;
      const sf::Vector2f door_centre = door_pos_cmp.getCenter();
      sf::Vector2f back = player_pos_cmp.position;
      // a door in a horizontal wall is passed through north-south, one in a vertical wall east-west
      if ( Cmp::University::ObjectiveDoor::is_horizontal( door_cmp.sprite_idx ) )
      {
        back.y = door_pos_cmp.position.y + ( player_centre.y < door_centre.y ? -player_pos_cmp.size.y : door_pos_cmp.size.y );
      }
      else { back.x = door_pos_cmp.position.x + ( player_centre.x < door_centre.x ? -player_pos_cmp.size.x : door_pos_cmp.size.x ); }
      get_systems_event_queue().trigger( Events::UpdatePlayerPositionEvent( back ) );
    }
    Factory::UniversityDoor::close( reg(), door_entt, m_reserved_sm.lock(), m_npc_navmesh.lock() );
    m_sound_bank.get_effect( "door_closing" ).play();
  }
  else
  {
    Factory::UniversityDoor::open( reg(), door_entt, m_reserved_sm.lock(), m_npc_navmesh.lock() );
    m_sound_bank.get_effect( "door_opening" ).play();
  }
}

void UniversityRoomDoorSystem::update( sf::Time dt )
{
  std::vector<entt::entity> worn_through;
  for ( auto [door_entt, door_cmp, wear_cmp] : reg().view<Cmp::University::RoomDoor, Cmp::University::WearLevel>().each() )
  {
    // the next knock comes at once, but the wear stays
    if ( door_cmp.open or not is_knocked( door_entt ) )
    {
      wear_cmp.knock_timer = Cmp::University::WearLevel::kKnockInterval;
      continue;
    }
    wear_cmp.knock_timer += dt;
    if ( wear_cmp.knock_timer < Cmp::University::WearLevel::kKnockInterval ) continue;
    wear_cmp.knock_timer = sf::Time::Zero;
    knock( door_entt );
    if ( wear_cmp.m_level <= 0.f ) worn_through.push_back( door_entt );
  }
  for ( const auto door_entt : worn_through )
  {
    SPDLOG_INFO(
        "University room door knocked down at ({}, {})",
        reg().get<Cmp::Position>( door_entt ).x(),
        reg().get<Cmp::Position>( door_entt ).y()
    );
    Factory::UniversityDoor::destroy( reg(), door_entt, m_reserved_sm.lock(), m_npc_navmesh.lock() );
    // the breaking cuts off the last knock
    m_sound_bank.get_effect( "door_banging" ).stop();
    m_sound_bank.get_effect( "door_breaking" ).play();
  }
}

bool UniversityRoomDoorSystem::is_knocked( entt::entity door ) const
{
  const sf::Vector2i door_cell = Utils::Grid::px_to_cell( reg().get<Cmp::Position>( door ).getCenter() );
  for ( auto [npc_entt, npc_pos_cmp, searchlight_cmp, dir_cmp] :
        reg().view<Cmp::Position, Cmp::Npc::WatchmanSearchlight, Cmp::Direction>( entt::exclude<Cmp::LerpPosition> ).each() )
  {
    // only on the player's trail: an idle patrol turns away from a closed door
    if ( not searchlight_cmp.locked_on_player and searchlight_cmp.footstep_target == entt::null ) continue;
    const sf::Vector2i step{ static_cast<int>( std::round( dir_cmp.x ) ), static_cast<int>( std::round( dir_cmp.y ) ) };
    if ( std::abs( step.x ) + std::abs( step.y ) != 1 ) continue;
    if ( Utils::Grid::px_to_cell( npc_pos_cmp.getCenter() ) + step == door_cell ) return true;
  }
  return false;
}

void UniversityRoomDoorSystem::knock( entt::entity door )
{
  auto &wear_cmp = reg().get<Cmp::University::WearLevel>( door );
  const auto wear = static_cast<float>( std::max( 1, Sys::PersistSystem::get<Cmp::Persist::UniversityDoorKnockWear>( reg() ).get_value() ) );
  const float worn = std::min( wear, wear_cmp.m_level );
  wear_cmp.m_level -= wear;
  m_sound_bank.get_effect( "door_banging" ).play();

  if ( Sys::PersistSystem::get<Cmp::Persist::ShowDamageText>( reg() ).get_value() and worn > 0.f )
  {
    // rising from the top-centre of the door
    const auto &pos_cmp = reg().get<Cmp::Position>( door );
    const sf::Vector2f popup_pos{ pos_cmp.position.x + ( pos_cmp.size.x / 2.f ), pos_cmp.position.y };
    reg().emplace<Cmp::DamagePopup>(
        reg().create(),
        Cmp::DamagePopup{
            .kind = Cmp::DamagePopup::Kind::TARGET,
            .world_pos = popup_pos,
            .amount = worn,
            .lines = {},
        }
    );
  }
}

} // namespace Game::Sys
