#include <Audio/SoundBank.hpp>
#include <Components/Persistent/DiggingDamagePerHit.hpp>
#include <Components/Persistent/ShovelObstacleDigWear.hpp>
#include <Components/Player/DiggingTimer.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/SelectedPosition.hpp>
#include <Components/UUID.hpp>
#include <Components/University/PassageKeyChest.hpp>
#include <Components/University/SecretPassage.hpp>
#include <Components/University/SecretPassageDoor.hpp>
#include <Components/University/TntBarrel.hpp>
#include <Events/CreateItemEvent.hpp>
#include <Events/PlayerActionEvent.hpp>
#include <Events/PlayerNoiseEvent.hpp>
#include <Events/UpdateDmgEvent.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <Factory/PlayerFactory.hpp>
#include <Factory/UniversityFactory.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/UniversitySecretPassageSystem.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Player.hpp>

#include <SFML/Audio/Sound.hpp>
#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <string>
#include <tuple>
#include <vector>

namespace Game::Sys
{

UniversitySecretPassageSystem::UniversitySecretPassageSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseSystem( reg, window, sound_bank )
{
  std::ignore = get_systems_event_queue().sink<Events::PlayerActionEvent>().connect<&UniversitySecretPassageSystem::on_player_action>( this );
}

void UniversitySecretPassageSystem::init(
    const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &watchman_navmesh,
    const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &building_sm
)
{
  m_npc_navmesh = npc_navmesh;
  m_watchman_navmesh = watchman_navmesh;
  m_reserved_sm = reserved_sm;
  m_building_sm = building_sm;
}

void UniversitySecretPassageSystem::update( sf::Time dt )
{
  // collected first: opening an end changes the passage it's in
  std::vector<std::pair<entt::entity, std::size_t>> blown;
  bool burning = false;
  for ( auto [passage_entt, passage_cmp] : reg().view<Cmp::University::SecretPassage>().each() )
  {
    for ( std::size_t i = 0; i < passage_cmp.ends.size(); ++i )
    {
      auto &end_cmp = passage_cmp.ends.at( i );
      if ( not end_cmp.fuse ) continue;
      *end_cmp.fuse -= dt;
      if ( *end_cmp.fuse > sf::Time::Zero )
      {
        burning = true;
        continue;
      }
      end_cmp.fuse.reset();
      blown.emplace_back( passage_entt, i );
    }
  }
  // e.g. the last lit end was opened by other means first
  if ( m_fuse_burning and not burning ) m_sound_bank.get_effect( "bomb_fuse" ).stop();
  m_fuse_burning = burning;
  for ( const auto &[passage_entt, end] : blown )
  {
    m_sound_bank.get_effect( "bomb_detonate" ).play();
    break_open( passage_entt, end );
    SPDLOG_INFO( "University secret passage door blown open" );
  }
}

void UniversitySecretPassageSystem::on_player_action( const Events::PlayerActionEvent &event )
{
  if ( event.action == Events::PlayerActionEvent::GameActions::ATTACK ) { swing_shovel(); }
  else if ( event.action == Events::PlayerActionEvent::GameActions::ACTIVATE )
  {
    use_on_door();
    open_storage();
  }
}

UniversitySecretPassageSystem::DoorEnd UniversitySecretPassageSystem::faced_door()
{
  for ( auto [door_entt, door_cmp, door_pos_cmp] : reg().view<Cmp::University::SecretPassageDoor, Cmp::Position>().each() )
  {
    if ( not Utils::Player::is_player_facing( reg(), door_pos_cmp ) ) continue;
    // an opened door stays tagged, see Cmp::University::SecretPassageDoor
    const auto *passage_cmp = reg().try_get<Cmp::University::SecretPassage>( door_cmp.passage );
    if ( not passage_cmp or passage_cmp->ends.at( door_cmp.end ).open ) continue;
    return DoorEnd{
        .passage = door_cmp.passage,
        .end = door_cmp.end,
        .door = door_entt,
    };
  }
  return {};
}

void UniversitySecretPassageSystem::swing_shovel()
{
  const auto [_, inventory_type, _] = Utils::Player::get_inventory( reg() );
  // a broken shovel is useless
  if ( inventory_type != "item.shovel" or Utils::Player::get_inventory_wear_level( reg() ) <= 0 ) return;

  // as ActionSystem's digging: the last door hit stays selected until the cooldown is over. Only the doors' selections are
  // cleared, so an NPC selected by this same swing (ActionSystem's melee) keeps its own
  if ( not Utils::Player::is_digging_on_cooldown( reg() ) )
  {
    const auto selected_view = reg().view<Cmp::SelectedPosition, Cmp::University::SecretPassageDoor>();
    const std::vector<entt::entity> selected( selected_view.begin(), selected_view.end() );
    reg().remove<Cmp::SelectedPosition>( selected.begin(), selected.end() );
  }

  const DoorEnd faced = faced_door();
  auto *passage_cmp = reg().try_get<Cmp::University::SecretPassage>( faced.passage );
  if ( not passage_cmp )
  {
    // a swing at nothing, as ActionSystem::play_melee_sound(): the university sends no DIG, which plays it elsewhere
    auto &whip = m_sound_bank.get_effect( "axe_whip" );
    if ( reg().view<Cmp::SelectedPosition>()->empty() and whip.getStatus() != sf::Sound::Status::Playing ) whip.play();
    return;
  }
  if ( Utils::Player::is_digging_on_cooldown( reg() ) ) return;

  const Cmp::Position door_pos_cmp = reg().get<Cmp::Position>( faced.door );
  reg().emplace_or_replace<Cmp::SelectedPosition>( faced.door, door_pos_cmp.position );
  reg().emplace_or_replace<Cmp::Player::DiggingTimer>( Utils::Player::get_entity( reg() ) );
  const float wear = Sys::PersistSystem::get<Cmp::Persist::ShovelObstacleDigWear>( reg() ).get_value();
  get_systems_event_queue().trigger( Events::UpdateDmgEvent( Utils::Player::get_inventory_entt( reg() ), wear ) );

  auto &end_cmp = passage_cmp->ends.at( faced.end );
  end_cmp.wear -= static_cast<float>( Sys::PersistSystem::get<Cmp::Persist::DiggingDamagePerHit>( reg() ).get_value() );
  if ( end_cmp.wear > 0.f )
  {
    m_sound_bank.get_effect( "pickaxe" + std::to_string( Cmp::RandomInt( 1, 6 ).gen() ) ).play();
    if ( const auto *uuid_cmp = reg().try_get<Cmp::UUID>( faced.door ) ) { Factory::Obstacle::add_dig_hit_effects( reg(), door_pos_cmp, *uuid_cmp ); }
    return;
  }

  for ( const auto door : end_cmp.doors )
  {
    if ( const auto *door_pos_cmp = reg().try_get<Cmp::Position>( door ) ) Factory::Obstacle::add_dig_break_effects( reg(), *door_pos_cmp );
  }
  break_open( faced.passage, faced.end );
  SPDLOG_INFO( "University secret passage door smashed open" );
}

void UniversitySecretPassageSystem::use_on_door()
{
  const DoorEnd faced = faced_door();
  auto *passage_cmp = reg().try_get<Cmp::University::SecretPassage>( faced.passage );
  if ( not passage_cmp ) return;
  const auto [_, inventory_type, _] = Utils::Player::get_inventory( reg() );

  if ( inventory_type == "item.bomb" )
  {
    auto &end_cmp = passage_cmp->ends.at( faced.end );
    // one bomb per end at a time
    if ( end_cmp.fuse ) return;
    Factory::Player::destroy_inventory( reg(), "item.bomb" );
    end_cmp.fuse = kBombFuse;
    m_fuse_burning = true;
    m_sound_bank.get_effect( "bomb_fuse" ).play();
    return;
  }

  if ( inventory_type == "item.passagekey" )
  {
    // one key opens both ends, quietly
    Factory::Player::destroy_inventory( reg(), "item.passagekey" );
    m_sound_bank.get_effect( "crypt_open" ).play();
    const std::size_t end_count = passage_cmp->ends.size();
    for ( std::size_t i = 0; i < end_count; ++i )
    {
      open_end( faced.passage, i );
    }
    SPDLOG_INFO( "University secret passage unlocked" );
  }
}

void UniversitySecretPassageSystem::open_storage()
{
  // the storage next to the player, and what it holds
  entt::entity storage = entt::null;
  Sys::ItemKey item;
  for ( auto [barrel_entt, barrel_cmp, barrel_pos_cmp] : reg().view<Cmp::University::TntBarrel, Cmp::Position>().each() )
  {
    if ( barrel_cmp.opened or not Utils::Player::is_player_near( reg(), barrel_pos_cmp ) ) continue;
    storage = barrel_entt;
    item = Sys::ItemKey( "item.bomb" );
    break;
  }
  if ( storage == entt::null )
  {
    for ( auto [chest_entt, chest_cmp, chest_pos_cmp] : reg().view<Cmp::University::PassageKeyChest, Cmp::Position>().each() )
    {
      if ( chest_cmp.opened or not Utils::Player::is_player_near( reg(), chest_pos_cmp ) ) continue;
      storage = chest_entt;
      item = Sys::ItemKey( "item.passagekey" );
      break;
    }
  }
  if ( storage == entt::null ) return;

  // a reward for the player (see Sys::ItemSystem): it joins a stack of the same item, else takes an empty slot, else
  // stays on the ground beside the opened storage. Only opened once the item exists: with no free cell to drop it on,
  // the player can try again
  bool dropped = false;
  get_systems_event_queue().trigger( Events::CreateItemEvent( reg().get<Cmp::Position>( storage ), item, "drop_loot", 0.f,
                                                              /*spawn_nearby=*/true, /*max_instances=*/1, storage,
                                                              [&dropped]( entt::entity ) { dropped = true; }, /*sting=*/true,
                                                              /*player_reward=*/true ) );
  if ( not dropped ) return;
  m_sound_bank.get_effect( "crypt_chest_open" ).play();
  Factory::University::destroy_storage( reg(), storage, m_reserved_sm.lock(), m_npc_navmesh.lock(), m_watchman_navmesh.lock() );
  SPDLOG_INFO( "University storage opened: {}", item.str() );
}

void UniversitySecretPassageSystem::break_open( entt::entity passage, std::size_t end )
{
  const auto *passage_cmp = reg().try_get<Cmp::University::SecretPassage>( passage );
  if ( not passage_cmp ) return;
  const sf::FloatRect door_px = Utils::Grid::cell_to_px( passage_cmp->ends.at( end ).cells );
  open_end( passage, end );
  m_sound_bank.get_effect( "pickaxe_final" ).play();
  get_systems_event_queue().trigger( Events::PlayerNoiseEvent{ .source = door_px.getCenter() } );
}

void UniversitySecretPassageSystem::open_end( entt::entity passage, std::size_t end )
{
  Factory::University::open_secret_end(
      reg(),
      passage,
      end,
      Factory::University::SecretPassageGrids{
          .reserved_sm = m_reserved_sm.lock(),
          .npc_navmesh = m_npc_navmesh.lock(),
          .watchman_navmesh = m_watchman_navmesh.lock(),
          .building_sm = m_building_sm.lock(),
      }
  );
}

} // namespace Game::Sys
