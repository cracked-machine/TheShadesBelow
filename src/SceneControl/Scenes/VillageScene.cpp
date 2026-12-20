#include <Audio/SoundBank.hpp>
#include <Components/Direction.hpp>
#include <Components/Persistent/DisplayResolution.hpp>
#include <Components/Persistent/PlayerStartPosition.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Player/FootstepType.hpp>
#include <Components/Player/LevelDepth.hpp>
#include <Components/Position.hpp>
#include <Components/SceneSettings/CollisionDetection.hpp>
#include <Components/SceneSettings/CurrentScene.hpp>
#include <Components/SceneSettings/Footsteps.hpp>
#include <Components/SceneSettings/FullMapView.hpp>
#include <Components/SceneSettings/Paused.hpp>
#include <Components/SceneSettings/Shaders.hpp>
#include <Components/SceneSettings/ShowDebugStats.hpp>
#include <Components/SceneSettings/ShowNavmesh.hpp>
#include <Components/SceneSettings/ShowPathFinding.hpp>
#include <Components/Stats/BaseAction.hpp>
#include <Components/Village/Path.hpp>
#include <Components/Village/VisibilityMask.hpp>
#include <Components/ZOrderValue.hpp>
#include <Events/UpdatePlayerPositionEvent.hpp>
#include <Factory/ParticleFactory.hpp>
#include <Factory/PathfindingFactory.hpp>
#include <Factory/PlayerFactory.hpp>
#include <Factory/ShaderFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <SceneControl/SceneData.hpp>
#include <SceneControl/Scenes/VillageScene.hpp>
#include <Sprites/FloorMesh.hpp>
#include <Systems/ActionSystem.hpp>
#include <Systems/AnimSystem.hpp>
#include <Systems/BaseSystem.hpp>
#include <Systems/FlyingSystem.hpp>
#include <Systems/FootstepSystem.hpp>
#include <Systems/InventorySystem.hpp>
#include <Systems/ItemSystem.hpp>
#include <Systems/LootSystem.hpp>
#include <Systems/ParticleSystem.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/PlayerSystem.hpp>
#include <Systems/ProcGen/LevelGenerator.hpp>
#include <Systems/ProcGen/VillageBuildingGenerator.hpp>
#include <Systems/ProcGen/VillagePathwayGenerator.hpp>
#include <Systems/ProcGen/VillagePropGenerator.hpp>
#include <Systems/Render/DebugOverlaySystem.hpp>
#include <Systems/Render/OverlayArbitrationSystem.hpp>
#include <Systems/Render/PauseOverlaySystem.hpp>
#include <Systems/Render/RenderGameSystem.hpp>
#include <Systems/Render/TooltipOverlaySystem.hpp>
#include <Systems/Render/VisibilityMaskRenderSystem.hpp>
#include <Systems/ShaderSystem.hpp>
#include <Systems/Stores/SystemStore.hpp>
#include <Systems/Threats/DrKnoxSystem.hpp>
#include <Systems/Threats/NpcSystem.hpp>
#include <Systems/Threats/WatchmanSystem.hpp>
#include <Systems/VillageHorseSystem.hpp>
#include <Systems/VillageSignpostSystem.hpp>
#include <Systems/VillageStorageSystem.hpp>
#include <Utils/Player.hpp>
#include <Utils/Profiling.hpp>

#include <algorithm>
#include <string>

namespace Game::Scene
{

void VillageScene::on_init()
{
  SPDLOG_DEBUG( "Init {}", get_name() );

  m_sys.find<Sys::Store::Type::PersistSystem>().initialize_component_registry();
  m_sys.find<Sys::Store::Type::PersistSystem>().load_state();

  auto scene_settings_entt = m_reg.create();
  m_reg.emplace_or_replace<Cmp::SceneSettings::CurrentScene>( scene_settings_entt, Cmp::SceneSettings::SceneId::VILLAGE );
  m_reg.emplace_or_replace<Cmp::SceneSettings::CollisionDetection>( scene_settings_entt, true );
  m_reg.emplace_or_replace<Cmp::SceneSettings::ShowPathFinding>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::ShowNavmesh>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::FullMapView>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::ShowDebugStats>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::Paused>( scene_settings_entt, Cmp::SceneSettings::Paused::Reason::NONE );
  m_reg.emplace_or_replace<Cmp::SceneSettings::Shaders>( scene_settings_entt, true );
  m_reg.emplace_or_replace<Cmp::SceneSettings::Footsteps>( scene_settings_entt, true, true );

  m_scene_data = std::make_shared<SceneData>( "res/scenes/village.json" );

  // player start position
  auto [_, player_start_pos_px] = m_scene_data->get_player_start_position();
  Sys::PersistSystem::add<Cmp::Persist::PlayerStartPosition>( m_reg, player_start_pos_px );

  // Positions reserved from algorithmic changes. Must exist before anything below that creates or queries reserved entities.
  m_reserved_sm = std::make_shared<PathFinding::SpatialHashGrid>();
  m_item_sm = std::make_shared<PathFinding::SpatialHashGrid>();
  m_hazard_sm = std::make_shared<PathFinding::SpatialHashGrid>();
  m_sys.find<Sys::Store::Type::ItemSystem>().init( m_reserved_sm, m_item_sm );

  // create the player, or increment the level counter for the new level
  if ( m_reg.view<Cmp::Player::Character>().size() == 0 ) { Factory::Player::create_player( m_reg ); }
  else
  {
    Utils::Player::get_level_depth( m_reg ).increment_count( 1 );
    // every level starts with the Cmp::Persist::Starting* stats
    Utils::Player::reset_stats_to_starting( m_reg );
  }

  auto [map_size_grid, map_size_pixel] = m_scene_data->map_size();
  const auto &display_res = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( m_reg );
  auto &shader_sys = m_sys.find<Sys::Store::Type::ShaderSystem>();
  Factory::Shader::add_night_static( shader_sys, map_size_pixel );
  Factory::Shader::add_red_vignette( shader_sys, display_res );
  Factory::Shader::add_circular_distortion( shader_sys, display_res );
  Factory::Shader::add_tunnel_vision( shader_sys, display_res );
  Factory::Shader::add_dolly_zoom( shader_sys, display_res );
  Factory::Shader::add_screen_shudder( shader_sys, display_res );

  // build the hand-authored layout from the scene data
  auto &level_gen = m_sys.find<Sys::Store::Type::LevelGenerator>();
  level_gen.init( m_reserved_sm, m_item_sm );
  level_gen.build_scene_from_data( *m_scene_data );
  m_world_tile_sm = Factory::Pathfinding::create_world_tile_grid( m_reg );
  level_gen.set_world_tile_sm( m_world_tile_sm );

  // procedurally placed building outlines. Before the navmeshes, so they pick up the blocking walls.
  auto &building_gen = m_sys.find<Sys::Store::Type::VillageBuildingGenerator>();
  building_gen.init( m_reserved_sm, m_item_sm, m_world_tile_sm );
  building_gen.generate( map_size_grid );
  // the far-right building is the university: Dr Knox flees there (see DrKnoxSystem). Before the pathways, which route
  // around its sign.
  building_gen.mark_university( map_size_grid );
  auto &drknox_sys = m_sys.find<Sys::Store::Type::DrKnoxSystem>();
  drknox_sys.reset();
  m_sys.find<Sys::Store::Type::VillageHorseSystem>().reset();
  // the player's held in place for as long as Dr Knox's tooltip is shown
  const auto head_start = m_sys.find<Sys::Store::Type::TooltipOverlaySystem>().get_duration( "drknox_flee" );
  if ( not head_start ) { SPDLOG_WARN( "Tooltip 'drknox_flee' has no \"duration_s\": Dr Knox gets no head start" ); }
  drknox_sys.set_head_start( head_start.value_or( sf::Time::Zero ) );

  // hides building interiors from outside, and the outside from within a building
  const auto mask_entt = m_reg.create();
  m_reg.emplace<Cmp::Village::VisibilityMask>( mask_entt );
  m_reg.emplace<Cmp::ZOrderValue>( mask_entt, Cmp::Village::VisibilityMask::kZOrder );

  // pathways linking the building doorways and the player start. After the buildings (it routes around them),
  // before the navmeshes.
  auto &path_gen = m_sys.find<Sys::Store::Type::VillagePathwayGenerator>();
  path_gen.init( m_reserved_sm, m_item_sm );
  path_gen.generate( map_size_grid );

  // furniture inside the buildings and props over the open ground. After the pathways (the props keep clear of them),
  // before the navmeshes (which pick up the blocking cells) and the signposts (which avoid the props).
  auto &prop_gen = m_sys.find<Sys::Store::Type::VillagePropGenerator>();
  prop_gen.init( m_reserved_sm, m_item_sm, m_world_tile_sm );
  prop_gen.furnish_buildings();
  prop_gen.scatter_exterior( map_size_grid );

  // create navmeshes for pathfinding
  m_generic_npc_navmesh = Factory::Pathfinding::create_npc_navmesh( m_reg );
  m_ghost_navmesh = Factory::Pathfinding::create_ghost_navmesh( m_reg );
  m_player_navmesh = Factory::Pathfinding::create_player_navmesh( m_reg );
  m_open_navmesh = Factory::Pathfinding::create_open_navmesh( m_reg );
  // Watchmen keep to the paths and building floors
  m_watchman_navmesh = Factory::Pathfinding::create_village_watchman_navmesh( m_reg );
  m_loot_sm = Factory::Pathfinding::create_loot_grid( m_reg );

  reinit_system_spatial_maps();

  // signposts pointing to the university, placed once Dr Knox has gone in. After the navmeshes, which rule out blocked cells.
  m_sys.find<Sys::Store::Type::VillageSignpostSystem>().plan( map_size_grid );

  // create floor background
  auto floor_entity = m_reg.create();
  m_reg.emplace<Sprites::FloorMesh>( floor_entity, level_gen.get_void_sm(), m_scene_data, "sprite.graveyard.floor" );
  m_reg.emplace<Cmp::ZOrderValue>( floor_entity, Sprites::FloorMesh::kZOrder );

  m_sys.find<Sys::Store::Type::RenderGameSystem>().init_world_view();
}

void VillageScene::on_enter()
{
  SPDLOG_DEBUG( "Entering {}", get_name() );
  reinit_system_spatial_maps();

  auto &persistent_sys = m_sys.find<Sys::Store::Type::PersistSystem>();
  persistent_sys.initialize_component_registry();
  persistent_sys.load_state();

  // no village track yet: reuse the graveyard music
  m_sound_bank.stop_all();
  if ( m_sound_bank.get_music( "chase_music" ).getStatus() != sf::Sound::Status::Playing )
  {
    m_sound_bank.get_music( "chase_music" ).play();
    m_sound_bank.get_music( "chase_music" ).setLooping( true );
  }

  // prevent residual lerp movements from previous scene causing havoc in the new one
  Utils::Player::remove_lerp_cmp( m_reg );

  if ( m_just_spawned )
  {
    Sys::BaseSystem::get_systems_event_queue().trigger(
        Events::UpdatePlayerPositionEvent( sf::Vector2f( Sys::PersistSystem::get<Cmp::Persist::PlayerStartPosition>( m_reg ) ) ) );
    const auto &player_pos = Utils::Player::get_position( m_reg );
    SPDLOG_INFO( "Player entered village at position ({}, {})", player_pos.position.x, player_pos.position.y );
    m_just_spawned = false;
  }
  else if ( auto &drknox_sys = m_sys.find<Sys::Store::Type::DrKnoxSystem>(); drknox_sys.get_university_entered() )
  {
    // back from confronting Dr Knox: the player comes out of the university doorway, which closes behind them, and must
    // find their horse to end the game
    if ( const auto exit_px = drknox_sys.get_university_exit_px() )
    {
      Sys::BaseSystem::get_systems_event_queue().trigger( Events::UpdatePlayerPositionEvent( *exit_px ) );
      SPDLOG_INFO( "Player came out of the university at position ({}, {})", exit_px->x, exit_px->y );
    }
    drknox_sys.close_university_entrance();
    // after the player is placed, so the horse avoids the player's cell
    auto &horse_sys = m_sys.find<Sys::Store::Type::VillageHorseSystem>();
    horse_sys.spawn( m_scene_data->map_size().first );
    // the signposts now point the way to the horse
    if ( const auto horse_bounds = horse_sys.get_horse_bounds() )
    {
      m_sys.find<Sys::Store::Type::VillageSignpostSystem>().set_target_px( horse_bounds->getCenter() );
    }
  }

  // the village knows the player: full infamy, and every Watchman already out on the paths.
  // After the player is placed, so the spawns avoid the player's cell.
  Utils::Player::get_stats( m_reg ).apply(
      Cmp::BaseAction( Cmp::Stats::Health{}, Cmp::Stats::Fear{}, Cmp::Stats::Despair{}, Cmp::Stats::Infamy{ 100 }, {}, {} ) );
  m_sys.find<Sys::Store::Type::WatchmanSystem>().spawn_max_watchmen();

  // prevent the player from wandering off before the scene has loaded
  auto &player_dir = Utils::Player::get_direction( m_reg );
  player_dir = Cmp::Direction{ { 0.f, 0.f } };

  // check if the player inventory has a torch, if so light it up!
  Factory::Particle::add_flame_for_player_inventory_slot( m_reg );

  // Set the default footstep SFX for this scene
  m_reg.emplace_or_replace<Cmp::Player::Footstep>( Utils::Player::get_entity( m_reg ), Cmp::Player::Footstep::Type::GRASS );
}

void VillageScene::on_exit()
{
  SPDLOG_DEBUG( "Exiting {}", get_name() );
  // never leave the scene paused, e.g. with its sound effects still paused. Before the registry is cleared.
  m_sys.find<Sys::Store::Type::PauseOverlaySystem>().force_resume();
  m_reg.clear();

  m_sound_bank.get_music( "graveyard_music" ).stop();
  m_sys.find<Sys::Store::Type::FootstepSystem>().stop_footsteps_sound();
}

void VillageScene::do_update( sf::Time dt )
{
  ZoneScoped;

  // the pause menu and pausing tooltips pause gameplay: the world is still drawn, but nothing in it advances
  const bool paused = Sys::OverlayArbitrationSystem::active_modal( m_reg ) != Sys::OverlayArbitrationSystem::Modal::NONE;
  const sf::Time world_dt = paused ? sf::Time::Zero : dt;

  // clamp the step: the first frame after a level loads has a dt covering the whole load (several seconds),
  // which would otherwise expire the depth display before it is ever seen
  Utils::Player::get_level_depth( m_reg ).display_timer += std::min( world_dt, sf::milliseconds( 100 ) );

  if ( not paused )
  {
    PROFILED( m_sys.find<Sys::Store::Type::AnimSystem>().update( dt ) );
    // before anything that checks Utils::Player::is_flying() this frame
    PROFILED( m_sys.find<Sys::Store::Type::FlyingSystem>().update( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::NpcSystem>().update( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::WatchmanSystem>().update( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::DrKnoxSystem>().update( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::VillageSignpostSystem>().update() );
    PROFILED( m_sys.find<Sys::Store::Type::VillageHorseSystem>().update() );
    PROFILED( m_sys.find<Sys::Store::Type::VillageStorageSystem>().update() );
    PROFILED( m_sys.find<Sys::Store::Type::LootSystem>().check_loot_collision( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::LootSystem>().update_loot_container_particles() );
    // shovel cooldown, for smashing the building pots
    PROFILED( m_sys.find<Sys::Store::Type::ActionSystem>().update( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::FootstepSystem>().update( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::PlayerSystem>().update( dt ) );
    PROFILED( m_sys.find<Sys::Store::Type::InventorySystem>().update( dt ) );

    m_sys.find<Sys::Store::Type::ParticleSystem>().check_collsion( {} );
    PROFILED( m_sys.find<Sys::Store::Type::ParticleSystem>().update( dt ) );
  }

  // outside the pause check: the night static keeps animating while paused, other shaders freeze (see ShaderSystem::update)
  PROFILED( m_sys.find<Sys::Store::Type::ShaderSystem>().update( dt, paused ) );
  PROFILED( m_sys.find<Sys::Store::Type::RenderGameSystem>().update_camera( world_dt, m_scene_data->map_size().second,
                                                                            Sys::RenderGameSystem::CameraBounds::ClampToMap ) );
  PROFILED( m_sys.find<Sys::Store::Type::VisibilityMaskRenderSystem>().update( world_dt ) );
  PROFILED( m_sys.find<Sys::Store::Type::RenderGameSystem>().render_game( world_dt ) );
  // HUD, tooltip, pause and debug overlays, in one shared ImGui frame. Real dt even while paused, for ImGui.
  PROFILED( m_sys.find<Sys::Store::Type::OverlayArbitrationSystem>().update( dt, world_dt ) );
}

void VillageScene::reinit_system_spatial_maps()
{
  m_sys.find<Sys::Store::Type::NpcSystem>().init(
      Factory::Npc::NavGrids{
          .blocked = m_generic_npc_navmesh, .open = m_open_navmesh, .plant_permeable = m_ghost_navmesh, .paths_only = m_watchman_navmesh },
      m_reserved_sm, m_loot_sm, m_item_sm );
  // Watchmen spawn on the village paths
  std::vector<sf::Vector2f> path_positions;
  for ( auto [path_entt, pos_cmp] : m_reg.view<Cmp::Village::Path, Cmp::Position>().each() )
  {
    path_positions.push_back( pos_cmp.position );
  }
  m_sys.find<Sys::Store::Type::WatchmanSystem>().init( std::move( path_positions ), m_item_sm, m_hazard_sm );
  m_sys.find<Sys::Store::Type::DrKnoxSystem>().init( m_generic_npc_navmesh, m_watchman_navmesh );
  m_sys.find<Sys::Store::Type::VillageSignpostSystem>().init( m_generic_npc_navmesh, m_ghost_navmesh, m_player_navmesh, m_reserved_sm, m_item_sm );
  m_sys.find<Sys::Store::Type::VillageHorseSystem>().init( m_generic_npc_navmesh, m_ghost_navmesh, m_player_navmesh, m_reserved_sm, m_item_sm,
                                                           m_world_tile_sm );
  m_sys.find<Sys::Store::Type::VillageStorageSystem>().init( m_generic_npc_navmesh, m_ghost_navmesh, m_player_navmesh, m_watchman_navmesh,
                                                             m_reserved_sm, m_loot_sm );
  // this scene's own grids for shovel melee and pot smashing, otherwise ActionSystem keeps reading the previous scene's
  m_sys.find<Sys::Store::Type::ActionSystem>().init( m_generic_npc_navmesh, m_player_navmesh, m_ghost_navmesh, m_reserved_sm );
  m_sys.find<Sys::Store::Type::LootSystem>().init( m_generic_npc_navmesh, m_player_navmesh, m_ghost_navmesh, m_reserved_sm, m_loot_sm, m_item_sm );
  m_sys.find<Sys::Store::Type::ItemSystem>().init( m_reserved_sm, m_item_sm, m_generic_npc_navmesh, m_ghost_navmesh, m_loot_sm );
  m_sys.find<Sys::Store::Type::InventorySystem>().init( m_generic_npc_navmesh, m_player_navmesh, m_reserved_sm, m_item_sm, m_loot_sm,
                                                        m_ghost_navmesh );
  m_sys.find<Sys::Store::Type::PlayerSystem>().init( m_generic_npc_navmesh, m_player_navmesh, m_open_navmesh );
  m_sys.find<Sys::Store::Type::DebugOverlaySystem>().init( m_generic_npc_navmesh, m_reserved_sm, m_item_sm, m_hazard_sm );
}

entt::registry &VillageScene::registry() { return m_reg; }

} // namespace Game::Scene
