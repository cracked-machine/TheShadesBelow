#include <Audio/SoundBank.hpp>
#include <Components/AnimData.hpp>
#include <Components/Position.hpp>
#include <Components/RectBounds.hpp>
#include <Components/Village/Building.hpp>
#include <Components/Village/Storage.hpp>
#include <Components/UUID.hpp>
#include <Events/DestroyLootContainerEvent.hpp>
#include <Events/PlayerActionEvent.hpp>
#include <Factory/ParticleFactory.hpp>
#include <Factory/LootFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Systems/VillageStorageSystem.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Player.hpp>

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <vector>

namespace Game::Sys
{

VillageStorageSystem::VillageStorageSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseSystem( reg, window, sound_bank )
{
  std::ignore = get_systems_event_queue().sink<Events::PlayerActionEvent>().connect<&VillageStorageSystem::on_player_action>( this );
  std::ignore = get_systems_event_queue().sink<Events::DestroyLootContainerEvent>().connect<&VillageStorageSystem::on_destroy_loot_container>( this );
}

void VillageStorageSystem::init( const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &ghost_navmesh,
                                 const PathFinding::SpatialHashGridSharedPtr &player_navmesh,
                                 const PathFinding::SpatialHashGridSharedPtr &watchman_navmesh,
                                 const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &loot_sm )
{
  m_npc_navmesh = npc_navmesh;
  m_ghost_navmesh = ghost_navmesh;
  m_player_navmesh = player_navmesh;
  m_watchman_navmesh = watchman_navmesh;
  m_reserved_sm = reserved_sm;
  m_loot_sm = loot_sm;
}

void VillageStorageSystem::update()
{
  // a frame without ACTIVATE means E was released: the next ACTIVATE is a new press
  if ( not m_activate_seen ) { m_activate_held = false; }
  m_activate_seen = false;
}

void VillageStorageSystem::on_player_action( const Events::PlayerActionEvent &ev )
{
  if ( ev.action != Events::PlayerActionEvent::GameActions::ACTIVATE ) return;
  // one action per key press, not per frame the key is held
  m_activate_seen = true;
  if ( m_activate_held ) return;
  m_activate_held = true;

  if ( Utils::Player::is_flying( reg() ) ) return;
  // open after the view loop: opening destroys the storage entity and creates the loot
  entt::entity opened = entt::null;
  // Cmp::Village::Storage is an empty tag type, so the view yields only the entity and its Cmp::Position
  for ( auto [storage_entt, pos_cmp] : reg().view<Cmp::Village::Storage, Cmp::Position>().each() )
  {
    if ( not Utils::Player::is_player_facing( reg(), pos_cmp ) ) continue;
    opened = storage_entt;
    break;
  }
  if ( opened != entt::null ) open( opened, false );
}

void VillageStorageSystem::on_destroy_loot_container( const Events::DestroyLootContainerEvent &ev )
{
  const auto entt = ev.m_loot_container_entity;
  // e.g. already opened by an earlier hit this tick
  if ( not reg().valid( entt ) or not reg().all_of<Cmp::Position>( entt ) ) return;
  if ( reg().all_of<Cmp::Village::Storage>( entt ) )
  {
    open( entt, true );
    return;
  }
  // a pot: LootSystem breaks it and frees its cell in the other navmeshes, but knows nothing of the watchmen's.
  // Idempotent, so it doesn't matter whether LootSystem has handled the event yet.
  restore_floor( m_watchman_navmesh, reg().get<Cmp::Position>( entt ) );
}

void VillageStorageSystem::open( entt::entity storage_entt, bool smashed )
{
  // copy: the entity is destroyed below
  const Cmp::Position pos_cmp = reg().get<Cmp::Position>( storage_entt );
  // smashed like a pot, or opened like a chest
  m_sound_bank.get_effect( smashed ? "break_pot" : "crypt_chest_open" ).play();
  if ( smashed )
  {
    // the pots' break particles, see LootSystem::on_destroy_loot_container_event()
    auto particle_uuid = Cmp::UUID::generate();
    Factory::Particle::add_pot_ps( reg(), "graveyard.pot.particle.dig", 20, 2.f, 50.f, 10.f, particle_uuid, pos_cmp.position, pos_cmp.position.y );
  }

  if ( auto reserved_sm = m_reserved_sm.lock() ) reserved_sm->remove( storage_entt, pos_cmp );
  if ( auto player_navmesh = m_player_navmesh.lock() ) player_navmesh->remove( storage_entt, pos_cmp );
  reg().destroy( storage_entt );

  // the floor tile under it: walkable again for NPCs, whose navmeshes dropped the cell when they were built
  restore_floor( m_npc_navmesh, pos_cmp );
  restore_floor( m_ghost_navmesh, pos_cmp );
  restore_floor( m_watchman_navmesh, pos_cmp );

  // gold on the storage item's own cell. No reserved grid: the floor tile there is reserved.
  // clang-format off
  const auto loot_entt = Factory::Loot::create_loot_drop(
    reg(),
    Cmp::AnimData( Cmp::AnimData::Config{ .sprite_type = "sprite.crypt.loot.gold", .enabled = true } ),
    Cmp::RectBounds::scaled( pos_cmp.position, Constants::kGridSizePxF, 0.9f ).getBounds(),
    Factory::IncludePack<Cmp::Village::Building::Floor>{},
    Factory::ExcludePack<>{},
    Factory::ExcludePack<>{},
    /*zorder_offset=*/-8.f,
    nullptr,
    m_loot_sm.lock().get()
  );
  // clang-format on
  SPDLOG_INFO( "{} village storage at ({}, {}){}", smashed ? "Smashed" : "Opened", pos_cmp.position.x, pos_cmp.position.y,
               loot_entt == entt::null ? ": no cell for the gold" : "" );
}

void VillageStorageSystem::restore_floor( const PathFinding::SpatialHashGridWeakPtr &navmesh, const Cmp::Position &pos_cmp )
{
  const auto grid = navmesh.lock();
  if ( not grid ) return;
  const auto present = grid->at( pos_cmp );
  // Building::Floor is an empty tag type, so the view yields only the entity and its Cmp::Position
  for ( auto [floor_entt, floor_pos_cmp] : reg().view<Cmp::Village::Building::Floor, Cmp::Position>().each() )
  {
    if ( not floor_pos_cmp.findIntersection( pos_cmp ) ) continue;
    if ( std::ranges::find( present, floor_entt ) != present.end() ) continue;
    grid->insert( floor_entt, floor_pos_cmp );
  }
}

} // namespace Game::Sys
