
#include <Components/Stats/BurnAction.hpp>
#include <Components/Stats/CarryAction.hpp>
#include <Components/Stats/CollisionAction.hpp>
#include <Components/Stats/ConsumeAction.hpp>
#include <Components/Stats/DestroyAction.hpp>
#include <Components/Stats/ForageAction.hpp>
#include <Components/Stats/OfferingAction.hpp>
#include <Components/Stats/ProjectileAction.hpp>
#include <Components/Stats/ProximityAction.hpp>
#include <Components/Stats/SpawnAction.hpp>
#include <Systems/Stores/ActionJson.hpp>
#include <Systems/Stores/NpcStore.hpp>
#include <Utils/JsonDeserializer.hpp>

#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

#include <format>
#include <stdexcept>
#include <string>

namespace Game::Sys
{

namespace
{

PathFinding::QueryCompass make_compass( const std::string &value )
{
  if ( value == "cardinal" ) return PathFinding::QueryCompass::CARDINAL;
  if ( value == "ordinal" ) return PathFinding::QueryCompass::ORDINAL;
  if ( value == "both" ) return PathFinding::QueryCompass::BOTH;
  throw std::runtime_error( std::format( "unknown movement.compass '{}', expected cardinal, ordinal or both", value ) );
}

Cmp::Npc::Facing::Towards make_towards( const std::string &value )
{
  if ( value == "east" ) return Cmp::Npc::Facing::Towards::EAST;
  if ( value == "west" ) return Cmp::Npc::Facing::Towards::WEST;
  if ( value == "target" ) return Cmp::Npc::Facing::Towards::TARGET;
  if ( value == "player" ) return Cmp::Npc::Facing::Towards::PLAYER;
  throw std::runtime_error( std::format( "unknown facing '{}', expected east, west, target or player", value ) );
}

Cmp::Npc::HazardDamage make_hazard_damage( const nlohmann::json &j )
{
  return Cmp::Npc::HazardDamage{ .plant_embers = j.at( "plant_embers" ).get<int>(),
                                 .lava_particle = j.at( "lava_particle" ).get<int>(),
                                 .sinkhole = j.at( "sinkhole" ).get<int>(),
                                 .corruption = j.at( "corruption" ).get<int>(),
                                 .grave_damp = j.at( "grave_damp" ).get<int>() };
}

//! @brief Read the trait settings of one npc.json entry into `npc`. Throws on a missing key or a bad value.
void read_traits( const nlohmann::json &item_value, Cmp::Npc::NPC &npc )
{
  npc.damage_from_hazard = make_hazard_damage( item_value.at( "damage_from_hazard" ) );
  npc.damage_from_plants = item_value.at( "damage_from_plants" ).get<bool>();
  npc.ignore_dowsingrod = item_value.at( "ignore_dowsingrod" ).get<bool>();

  const auto &movement = item_value.at( "movement" );
  npc.compass = make_compass( movement.at( "compass" ).get<std::string>() );
  npc.grass_slowdown = movement.at( "grass_slowdown" ).get<float>();
  if ( npc.grass_slowdown < 0.0f or npc.grass_slowdown > 1.0f )
  {
    throw std::runtime_error( std::format( "movement.grass_slowdown {} is outside [0.0, 1.0]", npc.grass_slowdown ) );
  }

  if ( item_value.contains( "facing" ) )
  {
    const auto &facing = item_value.at( "facing" );
    npc.facing = Cmp::Npc::Facing{ .moving = make_towards( facing.at( "moving" ).get<std::string>() ),
                                   .stationary = make_towards( facing.at( "stationary" ).get<std::string>() ) };
    const auto sprite_count = npc.sprite_type_list.size();
    if ( sprite_count != 1 and sprite_count != 2 and sprite_count != 4 )
    {
      throw std::runtime_error( std::format( "has a facing but {} sprites, expected 1, 2 or 4", sprite_count ) );
    }
  }

  // optional; when present, replaces A* pathfinding while the player is out of chase_range (see Cmp::Npc::Wander)
  if ( item_value.contains( "wander" ) )
  {
    const auto &wander = item_value.at( "wander" );
    const int walk_max = wander.at( "walk_max" ).get<int>();
    const int chase_range = wander.at( "chase_range" ).get<int>();
    if ( walk_max < 1 ) { throw std::runtime_error( std::format( "wander.walk_max {} must be at least 1", walk_max ) ); }
    if ( chase_range < 1 ) { throw std::runtime_error( std::format( "wander.chase_range {} must be at least 1", chase_range ) ); }
    npc.wander = Cmp::Npc::Wander{ .walk_max = walk_max, .chase_range = chase_range, .direction = {}, .steps_remaining = 0 };
  }

  // optional; absent = the NPC spins no cobwebs (see Cmp::Npc::WebSpinner)
  if ( item_value.contains( "spins_webs" ) ) { npc.spins_webs = item_value.at( "spins_webs" ).get<bool>(); }

  // optional; absent = light holds the NPC back (see Cmp::Npc::IgnoresLight)
  if ( item_value.contains( "ignores_light" ) ) { npc.ignores_light = item_value.at( "ignores_light" ).get<bool>(); }

  // optional; absent = the NPC may enter the spawn area (see Cmp::Npc::AvoidsSpawn)
  if ( item_value.contains( "avoids_spawn" ) ) { npc.avoids_spawn = item_value.at( "avoids_spawn" ).get<bool>(); }
}

} // namespace

NpcStore::NpcStore( std::filesystem::path json_file_path )
    : StoreSingleton<NpcStore, Cmp::Npc::NPC>( std::move( json_file_path ) )
{
  init_store();
  SPDLOG_DEBUG( "NpcStore initialized" );
}

void NpcStore::init_store()
{
  nlohmann::json json = Utils::JsonDeserializer::load_json_file( m_json_file_path );
  for ( const auto &[item_key, item_value] : json.items() )
  {
    std::vector<Sys::SpriteKey> mtype_list;
    for ( const auto &sprite_json : item_value.at( "sprites" ) )
    {
      mtype_list.emplace_back( sprite_json.get<std::string>() );
    }

    auto lerp_speed = item_value.at( "lerpspeed" );

    Cmp::Npc::NPC npc( mtype_list, lerp_speed );
    npc.npc_type = key_type( item_key );
    if ( item_value.contains( "footsteps" ) ) { npc.footstep_sprite = Sys::SpriteKey( item_value.at( "footsteps" ).get<std::string>() ); }
    npc.damage_from_weapon = Detail::make_weapon_damage( item_value.at( "damage_from_weapon" ) );
    npc.damage_to_weapon = Detail::make_weapon_damage( item_value.at( "damage_to_weapon" ) );
    try
    {
      read_traits( item_value, npc );
    } catch ( const std::exception &e )
    {
      throw std::runtime_error( std::format( "{}: {}: {}", m_json_file_path.string(), item_key, e.what() ) );
    }
    for ( const auto &action_entry : item_value.at( "actions" ) )
    {
      for ( const auto &[action_key, action_value] : action_entry.items() )
      {
        try
        {
          if ( action_key == Cmp::BurnAction::kKey ) { npc.emplace( Detail::make_action<Cmp::BurnAction>( action_value ) ); }
          else if ( action_key == Cmp::CarryAction::kKey ) { npc.emplace( Detail::make_action<Cmp::CarryAction>( action_value ) ); }
          else if ( action_key == Cmp::ConsumeAction::kKey ) { npc.emplace( Detail::make_action<Cmp::ConsumeAction>( action_value ) ); }
          else if ( action_key == Cmp::DestroyAction::kKey ) { npc.emplace( Detail::make_action<Cmp::DestroyAction>( action_value ) ); }
          else if ( action_key == Cmp::ForageAction::kKey ) { npc.emplace( Detail::make_action<Cmp::ForageAction>( action_value ) ); }
          else if ( action_key == Cmp::SpawnAction::kKey ) { npc.emplace( Detail::make_action<Cmp::SpawnAction>( action_value ) ); }
          else if ( action_key == Cmp::ProximityAction::kKey ) { npc.emplace( Detail::make_action<Cmp::ProximityAction>( action_value ) ); }
          else if ( action_key == Cmp::OfferingAction::kKey ) { npc.emplace( Detail::make_action<Cmp::OfferingAction>( action_value ) ); }
          else if ( action_key == Cmp::ProjectileAction::kKey ) { npc.emplace( Detail::make_action<Cmp::ProjectileAction>( action_value ) ); }
          else if ( action_key == Cmp::CollisionAction::kKey ) { npc.emplace( Detail::make_action<Cmp::CollisionAction>( action_value ) ); }
          else { SPDLOG_WARN( "Unknown action key: {}", action_key ); }
        } catch ( const std::exception &e )
        {
          rethrow_with_context( item_key, action_key, action_value, e );
        }
      }
    }
    m_store.emplace( key_type( item_key ), std::move( npc ) );
    SPDLOG_DEBUG( "Loaded item: {}", item_key );
  }
  SPDLOG_DEBUG( "NPC store loaded with {} items", m_store.size() );
}

} // namespace Game::Sys