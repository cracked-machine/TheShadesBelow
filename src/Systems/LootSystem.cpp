#include <Audio/SoundBank.hpp>
#include <Components/AnimData.hpp>
#include <Components/DropCount.hpp>
#include <Components/DroppedBy.hpp>
#include <Components/FootStepTimer.hpp>
#include <Components/Inventory/FlashUIInventory.hpp>
#include <Components/Inventory/FlashUIWealth.hpp>
#include <Components/Inventory/PlayerInventorySlot.hpp>
#include <Components/Inventory/WearLevel.hpp>
#include <Components/Loot.hpp>
#include <Components/LootContainer.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Obstacle.hpp>
#include <Components/PathTile.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Player/Wealth.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/RectBounds.hpp>
#include <Components/Stats/BaseAction.hpp>
#include <Components/Stats/PlayerStats.hpp>
#include <Components/UUID.hpp>
#include <Components/Village/Storage.hpp>
#include <Events/CreateLootEvent.hpp>
#include <Events/DestroyLootContainerEvent.hpp>
#include <Events/DestroyLootEvent.hpp>
#include <Factory/LootFactory.hpp>
#include <Factory/ParticleFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/LootSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderSystem.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Optimizations.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <algorithm>

namespace Game::Sys
{

LootSystem::LootSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseSystem( reg, window, sound_bank )
{
  std::ignore = get_systems_event_queue().sink<Events::DestroyLootContainerEvent>().connect<&LootSystem::on_destroy_loot_container_event>( this );
  std::ignore = get_systems_event_queue().sink<Events::CreateLootEvent>().connect<&LootSystem::on_create_loot_event>( this );
  std::ignore = get_systems_event_queue().sink<Events::DestroyLootEvent>().connect<&LootSystem::on_destroy_loot_event>( this );
  SPDLOG_DEBUG( "LootSystem initialized" );
}

void LootSystem::update_loot_container_particles()
{
  Factory::Particle::delete_expired_particle_sprites( reg(), "graveyard.pot.particle.dig" );
}

void LootSystem::on_create_loot_event( const Events::CreateLootEvent &event )
{
  const bool has_source = reg().valid( event.m_source_entt );
  if ( has_source and event.m_max_instances > 0 )
  {
    const auto *drop_count_cmp = reg().try_get<Cmp::DropCount>( event.m_source_entt );
    if ( drop_count_cmp and drop_count_cmp->m_count >= event.m_max_instances ) return;
  }

  auto npc_navmesh = m_npc_navmesh.lock();
  auto ghost_navmesh = m_ghost_navmesh.lock();
  auto loot_sm = m_loot_sm.lock();
  auto reserved_sm = m_reserved_sm.lock();
  auto item_sm = m_item_sm.lock();
  const Utils::SpawnGrids grids{ npc_navmesh.get(), ghost_navmesh.get(), loot_sm.get(), reserved_sm.get(), item_sm.get() };
  auto cell = Utils::find_random_cell_near(
      event.m_source,
      kLootDropSearchRadius,
      [&]( const sf::Vector2f &cell_pos ) { return Utils::is_free_spawn_area( reg(), sf::FloatRect( cell_pos, Constants::kGridSizePxF ), grids ); }
  );
  if ( not cell )
  {
    SPDLOG_WARN( "No free cell to drop {} near [{},{}].", event.m_loot_type.str(), event.m_source.position.x, event.m_source.position.y );
    return;
  }

  // clang-format off
  auto loot_entt = Factory::Loot::create_loot_drop(
    reg(),
    Cmp::AnimData( Cmp::AnimData::Config{ .sprite_type = event.m_loot_type, .enabled = true } ),
    Cmp::RectBounds::scaled( *cell, Constants::kGridSizePxF, 0.9f ).getBounds(),
    Factory::IncludePack<>{},
    Factory::ExcludePack<Cmp::Player::Character, Cmp::Npc::NPC, Cmp::FootStepTimer, Cmp::Loot>{},
    Factory::ExcludePack<>{},
    /*zorder_offset=*/-8.f,
    reserved_sm.get(),
    loot_sm.get()
  );
  // clang-format on
  if ( loot_entt == entt::null ) return;

  // counted over the source's lifetime, so picking the loot up doesn't free a slot
  if ( has_source )
  {
    reg().get_or_emplace<Cmp::DropCount>( event.m_source_entt ).m_count++;
    // lets the loot be removed along with its source, e.g. when the plant burns
    if ( const auto *uuid_cmp = reg().try_get<Cmp::UUID>( event.m_source_entt ) )
    {
      reg().emplace_or_replace<Cmp::DroppedBy>( loot_entt, *uuid_cmp );
    }
  }
  if ( not event.m_sfx.empty() ) m_sound_bank.get_effect( event.m_sfx ).play();
}

void LootSystem::on_destroy_loot_event( const Events::DestroyLootEvent &event )
{
  if ( not reg().valid( event.m_loot_entity ) or not reg().all_of<Cmp::Loot>( event.m_loot_entity ) ) return;
  Factory::Loot::destroy_loot_drop( reg(), event.m_loot_entity, m_loot_sm.lock().get() );
}

void LootSystem::on_destroy_loot_container_event( const Events::DestroyLootContainerEvent &event )
{
  auto loot_entity = event.m_loot_container_entity;
  // already broken, e.g. hit by two arrows or caught in overlapping blasts in the same tick
  if ( not reg().valid( loot_entity ) or not reg().all_of<Cmp::LootContainer, Cmp::Position>( loot_entity ) ) return;
  // village storage holds gold, not a random drop: VillageStorageSystem opens it
  if ( reg().all_of<Cmp::Village::Storage>( loot_entity ) ) return;

  // copy the position: destroy_loot_container removes components from this entity
  Cmp::Position destroyed_pos_cmp = reg().get<Cmp::Position>( loot_entity );
  m_sound_bank.get_effect( "break_pot" ).play();
  Factory::Loot::destroy_loot_container( reg(), loot_entity );

  // add the position to the spatial grid so it can be used in pathfinding
  if ( PathFinding::SpatialHashGridSharedPtr pathfinding_navmesh = m_npc_navmesh.lock() )
    pathfinding_navmesh->insert( loot_entity, destroyed_pos_cmp );
  if ( PathFinding::SpatialHashGridSharedPtr ghost_navmesh = m_ghost_navmesh.lock() ) ghost_navmesh->insert( loot_entity, destroyed_pos_cmp );
  if ( PathFinding::SpatialHashGridSharedPtr player_navmesh = m_player_navmesh.lock() ) player_navmesh->remove( loot_entity, destroyed_pos_cmp );

  auto pot_particle_uuid = Cmp::UUID::generate();
  Factory::Particle::add_pot_ps(
      reg(),
      "graveyard.pot.particle.dig",
      20,
      2.f,
      50.f,
      10.f,
      pot_particle_uuid,
      destroyed_pos_cmp.position,
      destroyed_pos_cmp.position.y
  );

  // walkable ground a container stands on, e.g. a village building floor, is reserved from procgen but takes loot:
  // only check the reserved grid when something else holds the cell
  auto reserved_sm = m_reserved_sm.lock();
  if ( reserved_sm )
  {
    const auto reserved = reserved_sm->at( destroyed_pos_cmp );
    if ( std::ranges::all_of( reserved, [&]( entt::entity e ) { return reg().valid( e ) and reg().all_of<Cmp::PathTile>( e ); } ) )
    {
      reserved_sm.reset();
    }
  }

  //! @brief helper
  auto gen_loot = [&]( const Sprites::SpriteSheet &loot_ss )
  {
    // clang-format off
    auto dropped_loot_entt = Factory::Loot::create_loot_drop(
      reg(),
      Cmp::AnimData(Cmp::AnimData::Config{ 
        .sprite_type = loot_ss.type(), 
        .frame_index_offset = loot_ss.get_random_texture_index(), 
        .enabled = false 
      } ),
      sf::FloatRect( Utils::snap_to_grid( destroyed_pos_cmp.position ), Constants::kGridSizePxF ), 
      Factory::IncludePack<>{},
      Factory::ExcludePack<Cmp::Player::Character, Cmp::Obstacle>{}, 
      // no spatial exclude for the player: they may be adjacent to the container's tile when it breaks
      Factory::ExcludePack<Cmp::Obstacle>{},
      /*zorder_offset=*/-8.f, 
      reserved_sm.get(),
      m_loot_sm.lock().get()
    );
    // clang-format on
    if ( dropped_loot_entt != entt::null )
    {
      SPDLOG_DEBUG( "Loot was dropped at {},{}", destroyed_pos_cmp.position.x, destroyed_pos_cmp.position.y );
      m_sound_bank.get_effect( "drop_loot" ).play();
    }
  };

  Cmp::RandomInt do_drop( 0, 2 );
  auto pick = do_drop.gen();
  switch ( pick )
  {
    case 0: {
      const auto &loot_ss = Sys::SpriteStore::instance().get( "sprite.graveyard.loot.repair" );
      gen_loot( loot_ss );
      break;
    }
    case 1: {
      const auto &loot_ss = Sys::SpriteStore::instance().get( "sprite.graveyard.loot.health" );
      gen_loot( loot_ss );
      break;
    }
    default: {
      // nothing
      break;
    }
  };
}

void LootSystem::check_loot_collision( sf::Time dt )
{
  // Store both loot effects and the player velocities
  struct LootEffect
  {
    entt::entity loot_entity;
    Sys::SpriteKey type;
    entt::entity player_entity;
  };

  std::vector<LootEffect> loot_effects;
  const auto view_bounds = Utils::calculate_view_bounds( RenderSystem::get_world_view() );

  for ( auto [pc_entt, pc_cmp, pc_pos_cmp] : reg().view<Cmp::Player::Character, const Cmp::Position>().each() )
  {
    // reduce hitbox to prevent premature pickup
    auto player_hitbox = Cmp::RectBounds::scaled( pc_pos_cmp.position, pc_pos_cmp.size, 0.5f );
    for ( auto [loot_entt, loot_cmp, loot_pos_cmp, loot_sprite_anim] : reg().view<Cmp::Loot, Cmp::Position, Cmp::AnimData>().each() )
    {
      // always update the loot timer, even off screen loot
      loot_cmp.cooldown_timer += dt;

      // only process on-screen loot
      if ( not Utils::is_visible_in_view( view_bounds, loot_pos_cmp ) ) continue;
      if ( pc_pos_cmp.findIntersection( loot_pos_cmp ) and loot_cmp.cooldown_timer >= loot_cmp.timeout() )
      {
        // Store effect to apply after collision detection. Don't bother reseting the cmp timer, we're about to destroy the cmp.
        loot_effects.push_back( { loot_entt, loot_sprite_anim.m_sprite_type, pc_entt } );
      }
    }
  }

  // collects the loot: plays the pickup sound and removes the loot entity
  auto collect_loot = [this]( entt::entity loot_entity )
  {
    m_sound_bank.get_effect( "get_loot" ).play();
    Factory::Loot::destroy_loot_drop( reg(), loot_entity, m_loot_sm.lock().get() );
  };

  // Second pass: apply effects and remove loots
  for ( const auto &effect : loot_effects )
  {
    if ( !reg().valid( effect.player_entity ) ) continue;

    // Apply the effect
    if ( effect.type == "sprite.graveyard.loot.repair" )
    {
      // update the wear level of the first matching tool in the player inventory, if any: the selected slot first, then
      // the others in slot order
      const uint8_t slot_count = Utils::Player::get_inventory_slot_count( reg() );
      const uint8_t selected_idx = Utils::Player::get_selected_slot_idx( reg() );
      for ( uint8_t offset = 0; offset < slot_count; ++offset )
      {
        const auto weapons_entity = Utils::Player::get_inventory_slot_entt( reg(), static_cast<uint8_t>( ( selected_idx + offset ) % slot_count ) );
        if ( weapons_entity == entt::null ) continue;
        const auto &inventory_slot = reg().get<Cmp::PlayerInventorySlot>( weapons_entity );
        if ( inventory_slot.empty() ) continue;
        const auto &sprite_type = inventory_slot.m_item->sprite_type;
        if ( sprite_type.contains( "shovel" ) or sprite_type.contains( "bow" ) )
        {
          auto *wear_level_cmp = reg().try_get<Cmp::Inventory::WearLevel>( weapons_entity );
          if ( wear_level_cmp )
          {
            // increase weapon level by 50, up to max level 100
            wear_level_cmp->m_level = std::clamp( wear_level_cmp->m_level + 50.f, 0.f, 100.f );
            collect_loot( effect.loot_entity );

            // signal UI to flash
            auto flash_entt = reg().create();
            reg().emplace_or_replace<Cmp::FlashUIInventory>( flash_entt );

            break; // only repair (and consume) one tool per loot pickup
          }
        }
      }
    }
    else if ( effect.type == "sprite.crypt.loot.gold" )
    {
      auto *wealth_cmp = reg().try_get<Cmp::Player::Wealth>( effect.player_entity );
      if ( not wealth_cmp )
      {
        SPDLOG_WARN( "Player entt has no component: Cmp::Player::Wealth" );
        continue;
      }
      // signal UI to flash
      auto flash_entt = reg().create();
      reg().emplace_or_replace<Cmp::FlashUIWealth>( flash_entt );

      wealth_cmp->wealth += 1;
      collect_loot( effect.loot_entity );
    }
    else if ( effect.type == "sprite.graveyard.loot.health" )
    {
      auto *player_stats = reg().try_get<Cmp::PlayerStats>( effect.player_entity );
      if ( not player_stats )
      {
        SPDLOG_WARN( "Player entt has no component: Cmp::PlayerStats" );
        continue;
      }
      // signal UI to flash
      auto flash_entt = reg().create();
      reg().emplace_or_replace<Cmp::FlashUIWealth>( flash_entt );

      player_stats->apply( Cmp::BaseAction( Cmp::Stats::Health{ 10 }, {}, {}, {}, {}, {} ) );
      collect_loot( effect.loot_entity );
    }
    else { SPDLOG_WARN( "Unknown loot type encountered during pickup: {}", effect.type ); }
  }
}

} // namespace Game::Sys