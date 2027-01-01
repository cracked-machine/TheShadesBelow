#include <Components/AbsoluteRenderOffset.hpp>
#include <Components/AnimData.hpp>
#include <Components/Armable.hpp>
#include <Components/Armed.hpp>
#include <Components/DeathPosition.hpp>
#include <Components/Direction.hpp>
#include <Components/Greyscale.hpp>
#include <Components/Health.hpp>
#include <Components/Inventory/WearLevel.hpp>
#include <Components/Npc/Adder.hpp>
#include <Components/Npc/AvoidsSpawn.hpp>
#include <Components/Npc/Azazel.hpp>
#include <Components/Npc/Burryman.hpp>
#include <Components/Npc/Container.hpp>
#include <Components/Npc/Crow.hpp>
#include <Components/Npc/Drknox.hpp>
#include <Components/Npc/ElderMother.hpp>
#include <Components/Npc/Facing.hpp>
#include <Components/Npc/Footprint.hpp>
#include <Components/Npc/Friendly.hpp>
#include <Components/Npc/Ghost.hpp>
#include <Components/Npc/GrassSlowdown.hpp>
#include <Components/Npc/IgnoreDowsingRod.hpp>
#include <Components/Npc/IgnoresLight.hpp>
#include <Components/Npc/LerpSpeed.hpp>
#include <Components/Npc/Mimic.hpp>
#include <Components/Npc/MoveCompass.hpp>
#include <Components/Npc/NavLayer.hpp>
#include <Components/Npc/NoPathFinding.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Npc/PlantDamage.hpp>
#include <Components/Npc/Priest.hpp>
#include <Components/Npc/Shockwave.hpp>
#include <Components/Npc/ShockwaveTimer.hpp>
#include <Components/Npc/Skeleton.hpp>
#include <Components/Npc/Spider.hpp>
#include <Components/Npc/Tick.hpp>
#include <Components/Npc/Wander.hpp>
#include <Components/Npc/Watchman.hpp>
#include <Components/Npc/WatchmanSearchlight.hpp>
#include <Components/Npc/WebSpinner.hpp>
#include <Components/Npc/Wisp.hpp>
#include <Components/Persistent/NpcContainerSpawnDelay.hpp>
#include <Components/Persistent/NpcRenderOffset.hpp>
#include <Components/Persistent/NpcShockwaveFreq.hpp>
#include <Components/Persistent/NpcShockwaveResolution.hpp>
#include <Components/Player/NoPath.hpp>
#include <Components/Random.hpp>
#include <Components/UUID.hpp>
#include <Components/ZOrderValue.hpp>
#include <Factory/NpcFactory.hpp>
#include <Factory/ParticleFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/BaseSystem.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Stores/NpcStore.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Cardinal.hpp>
#include <Utils/Npc.hpp>
#include <Utils/Player.hpp>

#include <entt/entity/entity.hpp>
#include <numbers>
#include <spdlog/spdlog.h>
#include <utility>

namespace Game::Factory::Npc
{

void create_npc_container(
    entt::registry &reg, entt::entity entt, Cmp::Position pos_cmp, Sys::SpriteKey sprite_type, std::size_t sprite_tile_idx, float zorder
)
{
  reg.emplace_or_replace<Cmp::Armable>( entt );
  const auto &spawn_delay = Sys::PersistSystem::get<Cmp::Persist::NpcContainerSpawnDelay>( reg );
  reg.emplace_or_replace<Cmp::Npc::Container>( entt, "npc.skeleton", spawn_delay.get_value() );
  reg.emplace_or_replace<Cmp::Player::NoPath>( entt );
  reg.emplace_or_replace<Cmp::Npc::NoPathFinding>( entt );
  reg.emplace_or_replace<Cmp::Inventory::WearLevel>( entt, 100 );
  // clang-format off
  reg.emplace_or_replace<Cmp::AnimData>( entt, Cmp::AnimData::Config{ 
        .sprite_type = std::move(sprite_type), 
        .frame_index_offset = sprite_tile_idx,
        .enabled = true
  });
  // clang-format on
  reg.emplace_or_replace<Cmp::ZOrderValue>( entt, pos_cmp.position.y - zorder );
}

void destroy_npc_container( entt::registry &reg, entt::entity entt, const PathFinding::SpatialHashGridSharedPtr &reserved_sm )
{
  if ( reserved_sm )
  {
    if ( auto *pos_cmp = reg.try_get<Cmp::Position>( entt ) ) reserved_sm->remove( entt, *pos_cmp );
  }
  reg.remove<Cmp::Armed>( entt );
  reg.remove<Cmp::Npc::Container>( entt );
  reg.remove<Cmp::Player::NoPath>( entt );
  reg.remove<Cmp::Npc::NoPathFinding>( entt );

  reg.remove<Cmp::AnimData>( entt );
  reg.remove<Cmp::ZOrderValue>( entt );
}

bool create_shockwave( entt::registry &reg, entt::entity entt )
{
  // get the shockwave timer for the NPC
  auto *shockwave_timer = reg.try_get<Cmp::Npc::ShockwaveTimer>( entt );
  if ( not shockwave_timer ) { return false; }

  // check cooldown on this NPC shockwave timer
  sf::Time sw_emit_freq{ sf::milliseconds( Sys::PersistSystem::get<Cmp::Persist::NpcShockwaveFreq>( reg ).get_value() ) };
  if ( *shockwave_timer > sw_emit_freq )
  {
    // create a new entity for adding the shockwave component to the NPC position
    auto *npc_pos = reg.try_get<Cmp::Position>( entt );
    if ( not npc_pos )
    {
      SPDLOG_WARN( "Unable to get position from NPC entity" );
      return false;
    }
    auto npc_sw_entt = reg.create();
    int circle_resolution = Sys::PersistSystem::get<Cmp::Persist::NpcShockwaveResolution>( reg ).get_value();
    reg.emplace_or_replace<Cmp::Npc::Shockwave>( npc_sw_entt, npc_pos->getCenter(), circle_resolution );
    reg.emplace_or_replace<Cmp::Npc::ShockwaveTimer>( entt );
    return true;
  }
  return false;
}

void add_traits( entt::registry &reg, entt::entity entt, const Cmp::Npc::NPC &npc_cmp )
{
  reg.emplace_or_replace<Cmp::Npc::MoveCompass>( entt, npc_cmp.compass );
  reg.emplace_or_replace<Cmp::Npc::GrassSlowdown>( entt, npc_cmp.grass_slowdown );
  if ( npc_cmp.damage_from_plants ) { reg.emplace_or_replace<Cmp::Npc::PlantDamage>( entt ); }
  if ( npc_cmp.ignore_dowsingrod ) { reg.emplace_or_replace<Cmp::Npc::IgnoreDowsingRod>( entt ); }
  if ( npc_cmp.facing ) { reg.emplace_or_replace<Cmp::Npc::Facing>( entt, *npc_cmp.facing ); }
  if ( npc_cmp.wander ) { reg.emplace_or_replace<Cmp::Npc::Wander>( entt, *npc_cmp.wander ); }
  if ( npc_cmp.spins_webs ) { reg.emplace_or_replace<Cmp::Npc::WebSpinner>( entt ); }
  if ( npc_cmp.ignores_light ) { reg.emplace_or_replace<Cmp::Npc::IgnoresLight>( entt ); }
  if ( npc_cmp.avoids_spawn ) { reg.emplace_or_replace<Cmp::Npc::AvoidsSpawn>( entt ); }
}

namespace
{

//! @brief The navmesh an NPC of `npc_type` walks on: wisps and the ElderMother roam the open navmesh, ghosts pass
//! through plants and Watchmen keep to the paths, each falling back to the blocked navmesh in scenes without theirs.
PathFinding::SpatialHashGridWeakPtr navmesh_for_type( const Sys::NpcKey &npc_type, const NavGrids &nav_grids )
{
  if ( npc_type == "npc.wisp" or npc_type == "npc.eldermother" ) { return nav_grids.open; }
  if ( npc_type == "npc.ghost" and not nav_grids.plant_permeable.expired() ) { return nav_grids.plant_permeable; }
  if ( npc_type == "npc.nightwatchman" and not nav_grids.paths_only.expired() ) { return nav_grids.paths_only; }
  return nav_grids.blocked;
}

} // namespace

void assign_nav_layer( entt::registry &reg, entt::entity entt, const NavGrids &nav_grids )
{
  auto navmesh = navmesh_for_type( reg.get<Cmp::Npc::NPC>( entt ).npc_type, nav_grids );
  if ( navmesh.expired() ) { reg.remove<Cmp::Npc::NavLayer>( entt ); }
  else { reg.emplace_or_replace<Cmp::Npc::NavLayer>( entt, std::move( navmesh ) ); }
}

entt::entity create_npc( entt::registry &reg, Cmp::Position pos_cmp, const Sys::NpcKey &npc_type, const NavGrids &nav_grids )
{
  const auto &npc_cmp = Sys::NpcStore::instance().get( npc_type );
  // the NPC's footprint and z-order offset come from its sprite sheet, so multiblock NPCs (grid_size > 1x1)
  // are top-left anchored at the spawn position, same as multiblock structures
  const auto &npc_ss = Sys::SpriteStore::instance().get( npc_cmp.sprite_type_list.front() );

  // create a new entity for the NPC at the spawn position
  auto new_pos_entity = reg.create();
  reg.emplace_or_replace<Cmp::Position>( new_pos_entity, pos_cmp.position, npc_ss.sprite_size() );
  reg.emplace_or_replace<Cmp::Npc::Footprint>( new_pos_entity, npc_ss );
  reg.emplace_or_replace<Cmp::Armable>( new_pos_entity );
  reg.emplace_or_replace<Cmp::ZOrderValue>( new_pos_entity, npc_ss.zorder( 0, pos_cmp.position.y ) );
  reg.emplace_or_replace<Cmp::Direction>( new_pos_entity, sf::Vector2f{ 0, 0 } );
  reg.emplace_or_replace<Cmp::UUID>( new_pos_entity, Cmp::UUID::generate() );
  reg.emplace_or_replace<Cmp::Npc::NPC>( new_pos_entity, npc_cmp );
  // weapon hits drain it by the NPC's damage_from_weapon (npc.json); at zero the NPC dies
  reg.emplace_or_replace<Cmp::Health>( new_pos_entity, 100.f );
  // lift the sprite so it looks centred on its grid cell, as the player does. Visual only
  reg.emplace_or_replace<Cmp::AbsoluteRenderOffset>(
      new_pos_entity,
      sf::Vector2f{ 0.f, Sys::PersistSystem::get<Cmp::Persist::NpcRenderOffset>( reg ).get_value() }
  );

  // clang-format off
  reg.emplace_or_replace<Cmp::AnimData>( new_pos_entity, Cmp::AnimData::Config{ 
        .sprite_type = npc_cmp.sprite_type_list.front(), 
        .enabled = true
  });
  // clang-format on

  add_traits( reg, new_pos_entity, npc_cmp );
  assign_nav_layer( reg, new_pos_entity, nav_grids );

  SPDLOG_DEBUG( "Spawned NPC {} ({}) at position ({}, {})", static_cast<int>( new_pos_entity ), npc_type, pos_cmp.position.x, pos_cmp.position.y );

  if ( npc_type == "npc.ghost" )
  {
    reg.emplace_or_replace<Cmp::Npc::Ghost>( new_pos_entity );
    reg.emplace_or_replace<Cmp::Npc::LerpSpeed>( new_pos_entity, npc_cmp.m_lerp_speed );
  }
  else if ( npc_type == "npc.nightwatchman" )
  {
    reg.emplace_or_replace<Cmp::Npc::Watchman>( new_pos_entity );
    reg.emplace_or_replace<Cmp::Npc::LerpSpeed>( new_pos_entity, npc_cmp.m_lerp_speed );
    // randomize the initial sweep phase and idle-facing direction so multiple Watchmen don't
    // sweep/patrol in lockstep
    Cmp::RandomFloat sweep_phase_rng( 0.f, 2.f * std::numbers::pi_v<float> );
    Cmp::RandomInt idle_direction_rng( 0, 3 );
    reg.emplace_or_replace<Cmp::Npc::WatchmanSearchlight>(
        new_pos_entity,
        Cmp::Npc::WatchmanSearchlight{
            .sweep_phase = sweep_phase_rng.gen(),
            .idle_direction = Utils::Cardinal( static_cast<Utils::Cardinal::Value>( idle_direction_rng.gen() ) )
        }
    );
  }
  else if ( npc_type == "npc.skeleton" )
  {
    reg.emplace_or_replace<Cmp::Npc::Skeleton>( new_pos_entity );
    reg.emplace_or_replace<Cmp::Npc::LerpSpeed>( new_pos_entity, npc_cmp.m_lerp_speed );
  }
  else if ( npc_type == "npc.priest" )
  {
    reg.emplace_or_replace<Cmp::Npc::Priest>( new_pos_entity );
    reg.emplace_or_replace<Cmp::Npc::LerpSpeed>( new_pos_entity, npc_cmp.m_lerp_speed );
    reg.emplace_or_replace<Cmp::Npc::ShockwaveTimer>( new_pos_entity );
    Factory::Npc::create_shockwave( reg, new_pos_entity );
  }
  else if ( npc_type == "npc.eldermother" )
  {
    reg.emplace_or_replace<Cmp::Npc::ElderMother>( new_pos_entity );
    reg.emplace_or_replace<Cmp::Npc::LerpSpeed>( new_pos_entity, npc_cmp.m_lerp_speed );
  }
  else if ( npc_type == "npc.wisp" )
  {
    reg.emplace_or_replace<Cmp::Npc::Wisp>( new_pos_entity );
    reg.emplace_or_replace<Cmp::Npc::LerpSpeed>( new_pos_entity, npc_cmp.m_lerp_speed );
    reg.emplace_or_replace<Cmp::Direction>( new_pos_entity, sf::Vector2f{ 1, 1 } );
    reg.emplace_or_replace<Cmp::Npc::Friendly>( new_pos_entity );
  }
  else if ( npc_type == "npc.ruinspider" or npc_type == "npc.cryptspider" )
  {
    reg.emplace_or_replace<Cmp::Npc::Spider>( new_pos_entity );
    reg.emplace_or_replace<Cmp::Npc::LerpSpeed>( new_pos_entity, npc_cmp.m_lerp_speed );
    reg.emplace_or_replace<Cmp::Direction>( new_pos_entity, sf::Vector2f{ 1, 1 } );
  }
  // crypt vermin: plain wanderers (see "wander" in npc.json), with no behaviour of their own
  else if ( npc_type == "npc.maggot" or npc_type == "npc.slug" or npc_type == "npc.rat" )
  {
    reg.emplace_or_replace<Cmp::Npc::LerpSpeed>( new_pos_entity, npc_cmp.m_lerp_speed );
  }
  else if ( npc_type == "npc.tick" )
  {
    reg.emplace_or_replace<Cmp::Npc::Tick>( new_pos_entity );
    reg.emplace_or_replace<Cmp::Npc::LerpSpeed>( new_pos_entity, npc_cmp.m_lerp_speed );
    reg.emplace_or_replace<Cmp::Direction>( new_pos_entity, sf::Vector2f{ 1, 1 } );
  }
  else if ( npc_type == "npc.adder" )
  {
    reg.emplace_or_replace<Cmp::Npc::Adder>( new_pos_entity );
    reg.emplace_or_replace<Cmp::Npc::LerpSpeed>( new_pos_entity, npc_cmp.m_lerp_speed );
    reg.emplace_or_replace<Cmp::Direction>( new_pos_entity, sf::Vector2f{ 1, 1 } );
  }
  else if ( npc_type == "npc.burryman" )
  {
    reg.emplace_or_replace<Cmp::Npc::Burryman>( new_pos_entity );
    reg.emplace_or_replace<Cmp::Npc::LerpSpeed>( new_pos_entity, npc_cmp.m_lerp_speed );
    reg.emplace_or_replace<Cmp::Direction>( new_pos_entity, sf::Vector2f{ 1, 1 } );
  }
  else if ( npc_type == "npc.crow" )
  {
    reg.emplace_or_replace<Cmp::Npc::Crow>( new_pos_entity );
    reg.emplace_or_replace<Cmp::Npc::Friendly>( new_pos_entity );
    reg.emplace_or_replace<Cmp::Npc::LerpSpeed>( new_pos_entity, npc_cmp.m_lerp_speed );
    reg.emplace_or_replace<Cmp::Direction>( new_pos_entity, sf::Vector2f{ 1, 1 } );
  }
  else if ( npc_type == "npc.azazel" ) { reg.emplace_or_replace<Cmp::Npc::Azazel>( new_pos_entity ); }
  else if ( npc_type == "npc.drknox" )
  {
    reg.emplace_or_replace<Cmp::Npc::Drknox>( new_pos_entity );
    reg.emplace_or_replace<Cmp::Npc::Friendly>( new_pos_entity );
  }
  else if ( npc_type == "npc.mimic" )
  {
    reg.emplace_or_replace<Cmp::Npc::Mimic>( new_pos_entity, Utils::Player::get_stats( reg ).luck() );
    reg.emplace_or_replace<Cmp::Greyscale>( new_pos_entity );
    reg.emplace_or_replace<Cmp::Npc::LerpSpeed>( new_pos_entity, npc_cmp.m_lerp_speed );
    reg.emplace_or_replace<Cmp::Direction>( new_pos_entity, sf::Vector2f{ 0, 0 } );
    reg.emplace_or_replace<Cmp::Npc::Friendly>( new_pos_entity );
  }
  return new_pos_entity;
}

void destroy_npc( entt::registry &reg, entt::entity entt )
{
  reg.destroy( entt );
}

void remove_npc_death_anim( entt::registry &reg, entt::entity entt )
{
  reg.remove<Cmp::DeathPosition>( entt );
  reg.remove<Cmp::AnimData>( entt );
  reg.remove<Cmp::ZOrderValue>( entt );
  reg.remove<Cmp::Position>( entt );
  SPDLOG_DEBUG( "Explosion animation complete, removing component from entity {}", static_cast<int>( entity ) );
}

} // namespace Game::Factory::Npc