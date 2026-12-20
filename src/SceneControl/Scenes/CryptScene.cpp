#include <Audio/SoundBank.hpp>
#include <Components/Crypt/RoomEnd.hpp>
#include <Components/Crypt/RoomStart.hpp>
#include <Components/Inventory/WorldItem.hpp>
#include <Components/Obstacle.hpp>
#include <Components/Particle/EmberParticleSprite.hpp>
#include <Components/Particle/LavaFireballParticleSprite.hpp>
#include <Components/Particle/NoteParticleSprite.hpp>
#include <Components/Persistent/CryptVariantOverride.hpp>
#include <Components/Persistent/DisplayResolution.hpp>
#include <Components/Persistent/PlayerStartPosition.hpp>
#include <Components/Player/FootstepType.hpp>
#include <Components/SceneSettings/CollisionDetection.hpp>
#include <Components/SceneSettings/CurrentScene.hpp>
#include <Components/SceneSettings/Footsteps.hpp>
#include <Components/SceneSettings/FullMapView.hpp>
#include <Components/SceneSettings/Paused.hpp>
#include <Components/SceneSettings/Shaders.hpp>
#include <Components/SceneSettings/ShowDebugStats.hpp>
#include <Components/SceneSettings/ShowNavmesh.hpp>
#include <Components/SceneSettings/ShowPathFinding.hpp>
#include <Components/WorldTile.hpp>
#include <Events/UpdatePlayerPositionEvent.hpp>
#include <Factory/CryptFactory.hpp>
#include <Factory/ParticleFactory.hpp>
#include <Factory/PathfindingFactory.hpp>
#include <Factory/ShaderFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <SceneControl/SceneData.hpp>
#include <SceneControl/Scenes/CryptScene.hpp>
#include <Sprites/FloorMesh.hpp>
#include <Systems/ActionSystem.hpp>
#include <Systems/AnimSystem.hpp>
#include <Systems/BaseSystem.hpp>
#include <Systems/Crypt/Variants/CryptVariant.hpp>
#include <Systems/Crypt/Variants/CryptVariantArbiter.hpp>
#include <Systems/CryptSystem.hpp>
#include <Systems/FootstepSystem.hpp>
#include <Systems/InventorySystem.hpp>
#include <Systems/ItemSystem.hpp>
#include <Systems/LootSystem.hpp>
#include <Systems/ParticleSystem.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/PlantSystem.hpp>
#include <Systems/PlayerSystem.hpp>
#include <Systems/ProcGen/DowsingGuideSystem.hpp>
#include <Systems/ProcGen/LevelGenerator.hpp>
#include <Systems/ProcGen/PassageSystem.hpp>
#include <Systems/Render/DebugOverlaySystem.hpp>
#include <Systems/Render/OverlayArbitrationSystem.hpp>
#include <Systems/Render/PauseOverlaySystem.hpp>
#include <Systems/Render/RenderGameSystem.hpp>
#include <Systems/ShaderSystem.hpp>
#include <Systems/Stores/SystemStore.hpp>
#include <Systems/Threats/CorruptionHazardSystem.hpp>
#include <Systems/Threats/NpcSystem.hpp>
#include <Systems/Threats/ShockwaveSystem.hpp>
#include <Systems/Threats/SinkHoleHazardSystem.hpp>
#include <Systems/Threats/WhirlpoolSystem.hpp>
#include <Utils/Player.hpp>
#include <Utils/Profiling.hpp>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <span>
#include <string>
#include <thread>
#include <vector>

namespace Game::Scene
{

namespace
{

//! @brief The rooms the crypt's hazard field never enters: the start room (spawn/exit) and the end room (objective).
//! @param crypt_sys The crypt system holding the rooms
//! @return std::vector<sf::FloatRect>
std::vector<sf::FloatRect> protected_rooms( Sys::CryptSystem &crypt_sys )
{
  return { crypt_sys.get_crypt_room_start().second, crypt_sys.get_crypt_room_end().second };
}

//! @brief The candidate seed cells of a crypt hazard field: open floor (world tiles without an obstacle) outside the
//!        protected areas and off reserved cells, the few nearest the map centre. A small pool, so the seed cell varies
//!        between crypts.
//! @param reg The crypt registry
//! @param reserved_sm Reserved cells, which are skipped
//! @param protected_areas Areas the field never enters
//! @param map_centre Pixel position of the map centre
//! @return std::vector<sf::Vector2f> Nearest first
std::vector<sf::Vector2f> hazard_seed_pool( entt::registry &reg, const PathFinding::SpatialHashGrid &reserved_sm,
                                            std::span<const sf::FloatRect> protected_areas, sf::Vector2f map_centre )
{
  static constexpr std::size_t kSeedPoolSize = 9;

  std::vector<sf::Vector2f> open_floor;
  for ( auto [tile_entt, pos_cmp] : reg.view<Cmp::WorldTile, Cmp::Position>( entt::exclude<Cmp::Obstacle> ).each() )
  {
    if ( std::ranges::any_of( protected_areas, [&]( const sf::FloatRect &area ) { return pos_cmp.findIntersection( area ).has_value(); } ) )
    {
      continue;
    }
    if ( not reserved_sm.at( pos_cmp ).empty() ) continue;
    open_floor.push_back( pos_cmp.position );
  }

  const auto dist_sq = [&]( sf::Vector2f pos ) { return ( pos + Constants::kGridSizePxF / 2.f - map_centre ).lengthSquared(); };
  const auto pool_end = open_floor.begin() + static_cast<std::ptrdiff_t>( std::min( open_floor.size(), kSeedPoolSize ) );
  std::ranges::partial_sort( open_floor, pool_end, {}, dist_sq );
  open_floor.erase( pool_end, open_floor.end() );
  return open_floor;
}

} // namespace

CryptScene::CryptScene( Audio::SoundBank &sound_bank, Sys::Store &system_store, entt::dispatcher &nav_event_dispatcher )
    : Scene( nav_event_dispatcher ),
      m_sound_bank( sound_bank ),
      m_sys( system_store )
{
}

CryptScene::~CryptScene() = default;

void CryptScene::on_init()
{
  SPDLOG_DEBUG( "Init {}", get_name() );

  auto &persist_sys = m_sys.find<Sys::Store::Type::PersistSystem>();
  persist_sys.initialize_component_registry();
  persist_sys.load_state();

  m_scene_data = std::make_shared<SceneData>( "res/scenes/crypt.json" );
  SPDLOG_DEBUG( "levelgen_tilelayer size: {}", m_scene_data->levelgen_tilelayer().size() );

  auto scene_settings_entt = m_reg.create();
  m_reg.emplace_or_replace<Cmp::SceneSettings::CurrentScene>( scene_settings_entt, Cmp::SceneSettings::SceneId::CRYPT );
  m_reg.emplace_or_replace<Cmp::SceneSettings::CollisionDetection>( scene_settings_entt, true );
  m_reg.emplace_or_replace<Cmp::SceneSettings::ShowPathFinding>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::ShowNavmesh>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::FullMapView>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::ShowDebugStats>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::Paused>( scene_settings_entt, Cmp::SceneSettings::Paused::Reason::NONE );
  m_reg.emplace_or_replace<Cmp::SceneSettings::Shaders>( scene_settings_entt, true );
  m_reg.emplace_or_replace<Cmp::SceneSettings::Footsteps>( scene_settings_entt, true, true );

  // initialise the persistent player start position from the scene configuration (json) data
  auto [_, player_start_pos_px] = m_scene_data->get_player_start_position();
  SPDLOG_DEBUG( "player start position {},{}", player_start_pos_px.x, player_start_pos_px.y );
  Sys::PersistSystem::add<Cmp::Persist::PlayerStartPosition>( m_reg, player_start_pos_px );

  auto [map_size_grid, map_size_pixel] = m_scene_data->map_size();

  auto &shader_sys = m_sys.find<Sys::Store::Type::ShaderSystem>();
  Factory::Shader::add_night_static( shader_sys, map_size_pixel );
  // the Flooded variant's water; inactive in every other crypt, which has no Cmp::Crypt::FloodMap
  Factory::Shader::add_crypt_flood( shader_sys, map_size_pixel );

  // Positions reserved from procgen/algorithmic changes. Must exist before generation starts,
  // since room/interior carving and passage caching below query and populate it.
  m_reserved_sm = std::make_shared<PathFinding::SpatialHashGrid>();
  m_item_sm = std::make_shared<PathFinding::SpatialHashGrid>();
  m_sys.find<Sys::Store::Type::CryptSystem>().init( nullptr, nullptr, m_reserved_sm, nullptr, m_item_sm );
  m_sys.find<Sys::Store::Type::PassageSystem>().init_reserved_sm( m_reserved_sm );
  m_sys.find<Sys::Store::Type::ItemSystem>().init( m_reserved_sm, m_item_sm );

  // create the empty game area
  auto &random_level_sys = m_sys.find<Sys::Store::Type::LevelGenerator>();
  random_level_sys.init( m_reserved_sm, m_item_sm );
  random_level_sys.build_scene_from_data( *m_scene_data );
  auto &crypt_sys = m_sys.find<Sys::Store::Type::CryptSystem>();
  auto &passage_sys = m_sys.find<Sys::Store::Type::PassageSystem>();
  passage_sys.init_scene_data( m_scene_data );

  // pick this crypt's design
  const int variant_override = Sys::PersistSystem::get<Cmp::Persist::CryptVariantOverride>( m_reg ).get_value();
  m_variant = Sys::Crypt::CryptVariantArbiter::with_default_variants().pick( crypt_sys, passage_sys, variant_override );
  passage_sys.set_config( m_variant->passage_config() );
  crypt_sys.set_variant( m_variant.get() );

  // initialise the game area
  const auto player_start_area = m_scene_data->get_spawn_area_bounds();
  auto start_room_entity = m_reg.create();
  m_reg.emplace_or_replace<Cmp::Crypt::RoomStart>( start_room_entity, player_start_area.position, player_start_area.size );
  m_variant->generate( map_size_grid );

  const auto &display_res = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( m_reg );
  Factory::Shader::add_red_vignette( shader_sys, display_res );
  Factory::Shader::add_screen_shudder( shader_sys, display_res );

  // hazard cells as a spreading-hazard variant's field grows; world tiles for its 3x3 spread lookups. World tiles
  // survive the room/passage carving (obstacles are components on them), so the grid can be built now.
  m_hazard_sm = std::make_shared<PathFinding::SpatialHashGrid>();
  m_world_tile_sm = Factory::Pathfinding::create_world_tile_grid( m_reg );

  // create navmeshes for pathfinding
  m_generic_npc_navmesh = Factory::Pathfinding::create_npc_navmesh( m_reg );
  m_open_navmesh = Factory::Pathfinding::create_open_navmesh( m_reg );
  m_loot_sm = Factory::Pathfinding::create_loot_grid( m_reg );
  m_player_navmesh = Factory::Pathfinding::create_player_navmesh( m_reg );
  reinit_navmesh();

  // finish the variant's layout (passages, chests, NPCs...) now the navmeshes exist, still behind the loading screen
  m_variant->post_generate();

  auto floor_entity = m_reg.create();
  m_reg.emplace<Sprites::FloorMesh>( floor_entity, random_level_sys.get_void_sm(), m_scene_data, "sprite.crypt.floor" );
  m_reg.emplace<Cmp::ZOrderValue>( floor_entity, Sprites::FloorMesh::kZOrder );

  // the flame z-order comes from each torch, not the player (who has not been moved to the start position yet)
  Factory::Particle::add_flame_for_world_items( m_reg, "crypt.torch.particle.flame" );

  // Hide the init behind a forced loading screen.
  std::this_thread::sleep_for( std::chrono::seconds( 1 ) );
}

void CryptScene::on_enter()
{
  // Initialize entities specific to the CryptScene
  SPDLOG_DEBUG( "Entering {}", get_name() );

  auto &persist_sys = m_sys.find<Sys::Store::Type::PersistSystem>();
  persist_sys.initialize_component_registry();
  persist_sys.load_state();

  m_sys.find<Sys::Store::Type::RenderGameSystem>().init_world_view();

  // the player is moved through PlayerSystem, which needs this scene's navmeshes to keep them in sync
  reinit_navmesh();
  m_sys.find<Sys::Store::Type::CryptSystem>().set_variant( m_variant.get() );

  if ( m_just_spawned )
  {
    Sys::BaseSystem::get_systems_event_queue().trigger(
        Events::UpdatePlayerPositionEvent( sf::Vector2f( Sys::PersistSystem::get<Cmp::Persist::PlayerStartPosition>( m_reg ) ) ) );
    m_just_spawned = false;
    if ( Utils::Player::get_mortality( m_reg ).state != Cmp::Player::Mortality::State::DEAD )
    {
      m_variant->on_first_enter();
      seed_hazard_field();
    }
  }

  // prevent the player from wandering off before the scene has loaded
  auto &player_dir = Utils::Player::get_direction( m_reg );
  player_dir = Cmp::Direction{ { 0.f, 0.f } };

  // Set the default footstep SFX for this scene
  m_reg.emplace_or_replace<Cmp::Player::Footstep>( Utils::Player::get_entity( m_reg ), Cmp::Player::Footstep::Type::STONE );

  // check if the player inventory has a torch, if so light it up!
  Factory::Particle::add_flame_for_player_inventory_slot( m_reg );

  m_sound_bank.stop_all();

  // Hide the sudden position update/camera pan behind a forced loading screen.
  std::this_thread::sleep_for( std::chrono::seconds( 1 ) );
}

void CryptScene::on_exit()
{
  SPDLOG_DEBUG( "Exiting {}", get_name() );
  // never leave the scene paused, e.g. with its sound effects still paused
  m_sys.find<Sys::Store::Type::PauseOverlaySystem>().force_resume();
  Factory::Crypt::destroy_crypt_shuffle_timer( m_reg );
  m_sys.find<Sys::Store::Type::CryptSystem>().set_variant( nullptr );
  m_sys.find<Sys::Store::Type::FootstepSystem>().stop_footsteps_sound();

  // Hide the sudden position update/camera pan behind a forced loading screen.
  std::this_thread::sleep_for( std::chrono::seconds( 1 ) );
}

void CryptScene::do_update( sf::Time dt )
{
  // the pause menu and pausing tooltips pause gameplay: the world is still drawn, but nothing in it advances
  const bool paused = Sys::OverlayArbitrationSystem::active_modal( m_reg ) != Sys::OverlayArbitrationSystem::Modal::NONE;
  const sf::Time world_dt = paused ? sf::Time::Zero : dt;

  if ( not paused )
  {
    PROFILED( m_sys.find<Sys::Store::Type::AnimSystem>().update( dt ) );
    PROFILED( update_hazard_field( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::NpcSystem>().update( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::FootstepSystem>().update( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::LootSystem>().check_loot_collision( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::CryptSystem>().update( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::PlantSystem>().update( dt ) );
    // advances the dig cooldown the shovel's cobweb hits start (see PlantSystem::player_plant_interact), and ends the
    // melee grace of NPCs spawned under the cursor
    PROFILED( m_sys.find<Sys::Store::Type::ActionSystem>().update( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::ShockwaveSystem>().update( dt ) );
    // whirlpools in the Flooded crypt
    PROFILED( m_sys.find<Sys::Store::Type::PlayerSystem>().update_gravity_well_pull( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::WhirlpoolSystem>().update() );
    PROFILED( m_sys.find<Sys::Store::Type::PlayerSystem>().update( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::PassageSystem>().update( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::DowsingGuideSystem>().update( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::InventorySystem>().update( dt ) );

    // lava fireballs and burning plant embers arc over the walls rather than colliding with them
    auto excludes = { std::string( Cmp::Particle::NoteParticleSprite::kPlayerNotesTag ),
                      std::string( Cmp::Particle::LavaFireballParticleSprite::kLavaPitTag ),
                      std::string( Cmp::Particle::EmberParticleSprite::kPlantTag ) };
    PROFILED( m_sys.find<Sys::Store::Type::ParticleSystem>().check_collsion( excludes ) );
    PROFILED( m_sys.find<Sys::Store::Type::ParticleSystem>().update( dt ) );
  }

  // outside the pause check: the night static keeps animating while paused, other shaders freeze (see ShaderSystem::update)
  PROFILED( m_sys.find<Sys::Store::Type::ShaderSystem>().update( dt, paused ) );
  PROFILED( m_sys.find<Sys::Store::Type::RenderGameSystem>().update_camera( world_dt, m_scene_data->map_size().second,
                                                                            Sys::RenderGameSystem::CameraBounds::ClampToMap ) );
  PROFILED( m_sys.find<Sys::Store::Type::RenderGameSystem>().render_game( world_dt ) );
  // HUD, shop, tooltip, grimoire, pause and debug overlays, in one shared ImGui frame. Real dt even while paused, for ImGui.
  PROFILED( m_sys.find<Sys::Store::Type::OverlayArbitrationSystem>().update( dt, world_dt ) );
}

void CryptScene::reinit_navmesh()
{
  m_sys.find<Sys::Store::Type::NpcSystem>().init( Factory::Npc::NavGrids{ .blocked = m_generic_npc_navmesh, .open = m_open_navmesh }, nullptr,
                                                  m_loot_sm, m_item_sm );
  // this scene's own grids for shovel melee, otherwise ActionSystem keeps reading the previous scene's
  m_sys.find<Sys::Store::Type::ActionSystem>().init( m_generic_npc_navmesh, m_player_navmesh, m_ghost_navmesh, m_reserved_sm );
  // cobwebs are plants: spun by the spiders, destroyed by shovel or torch fire
  m_sys.find<Sys::Store::Type::PlantSystem>().init( m_reserved_sm, m_world_tile_sm, m_item_sm, m_hazard_sm, m_generic_npc_navmesh, m_player_navmesh,
                                                    m_ghost_navmesh, m_loot_sm );
  m_sys.find<Sys::Store::Type::ItemSystem>().init( m_reserved_sm, m_item_sm, m_generic_npc_navmesh, nullptr, m_loot_sm );
  m_sys.find<Sys::Store::Type::InventorySystem>().init( m_generic_npc_navmesh, m_player_navmesh, m_reserved_sm, m_item_sm, m_loot_sm,
                                                        m_ghost_navmesh );
  m_sys.find<Sys::Store::Type::PassageSystem>().init_nav_mesh( m_generic_npc_navmesh );
  m_sys.find<Sys::Store::Type::DowsingGuideSystem>().init( m_generic_npc_navmesh );
  m_sys.find<Sys::Store::Type::CryptSystem>().init( m_generic_npc_navmesh, m_player_navmesh, m_reserved_sm, m_loot_sm, m_item_sm );
  m_sys.find<Sys::Store::Type::LootSystem>().init( m_generic_npc_navmesh, m_player_navmesh, nullptr, m_reserved_sm, m_loot_sm, m_item_sm );
  m_sys.find<Sys::Store::Type::PlayerSystem>().init( m_generic_npc_navmesh, m_player_navmesh, m_open_navmesh );
  m_sys.find<Sys::Store::Type::DebugOverlaySystem>().init( m_generic_npc_navmesh, m_reserved_sm, m_item_sm, m_hazard_sm );

  // the hazard systems are shared with the graveyard: switch them to the crypt rules. The field never enters the
  // start room (spawn/exit) or the end room (objective).
  const auto protected_areas = protected_rooms( m_sys.find<Sys::Store::Type::CryptSystem>() );
  auto &sinkhole_sys = m_sys.find<Sys::Store::Type::SinkHoleHazardSystem>();
  sinkhole_sys.init( m_reserved_sm, m_generic_npc_navmesh, m_world_tile_sm, m_loot_sm, m_item_sm, m_hazard_sm );
  sinkhole_sys.configure( protected_areas );
  auto &corruption_sys = m_sys.find<Sys::Store::Type::CorruptionHazardSystem>();
  corruption_sys.init( m_reserved_sm, m_generic_npc_navmesh, m_world_tile_sm, m_loot_sm, m_item_sm, m_hazard_sm );
  corruption_sys.configure( protected_areas );
}

void CryptScene::seed_hazard_field()
{
  const auto hazard = m_variant->spreading_hazard();
  if ( hazard == Sys::Crypt::SpreadingHazard::NONE ) return;

  const auto protected_areas = protected_rooms( m_sys.find<Sys::Store::Type::CryptSystem>() );
  const std::vector<std::vector<sf::Vector2f>> candidate_sets{
      hazard_seed_pool( m_reg, *m_reserved_sm, protected_areas, m_scene_data->map_size().second / 2.f ) };

  if ( hazard == Sys::Crypt::SpreadingHazard::SINKHOLE )
  {
    for ( const auto &new_sinkhole_pos : m_sys.find<Sys::Store::Type::SinkHoleHazardSystem>().init_hazard_field( candidate_sets ) )
    {
      remove_floor_tile( new_sinkhole_pos );
    }
  }
  else { m_sys.find<Sys::Store::Type::CorruptionHazardSystem>().init_hazard_field( candidate_sets ); }
}

void CryptScene::update_hazard_field( sf::Time dt )
{
  switch ( m_variant->spreading_hazard() )
  {
    case Sys::Crypt::SpreadingHazard::NONE:
      break;
    case Sys::Crypt::SpreadingHazard::SINKHOLE:
      // each new sinkhole cell takes the floor tile under it
      for ( const auto &pos : m_sys.find<Sys::Store::Type::SinkHoleHazardSystem>().update( dt ) )
      {
        remove_floor_tile( pos );
      }
      break;
    case Sys::Crypt::SpreadingHazard::CORRUPTION:
      m_sys.find<Sys::Store::Type::CorruptionHazardSystem>().update( dt );
      break;
  }
}

void CryptScene::remove_floor_tile( sf::Vector2f pos )
{
  for ( auto [floor_entt, floor_mesh] : m_reg.view<Sprites::FloorMesh>().each() )
  {
    floor_mesh.remove_tile( pos );
  }
}

entt::registry &CryptScene::registry() { return m_reg; }

} // namespace Game::Scene