#include <Audio/SoundBank.hpp>
#include <Components/Persistent/DisplayResolution.hpp>
#include <Components/Player/FootstepType.hpp>
#include <Components/SceneSettings/CollisionDetection.hpp>
#include <Components/SceneSettings/CurrentScene.hpp>
#include <Components/SceneSettings/Footsteps.hpp>
#include <Components/SceneSettings/FullMapView.hpp>
#include <Components/SceneSettings/Paused.hpp>
#include <Components/SceneSettings/PlayerStartPosition.hpp>
#include <Components/SceneSettings/Shaders.hpp>
#include <Components/SceneSettings/ShowDebugStats.hpp>
#include <Components/SceneSettings/ShowNavmesh.hpp>
#include <Components/SceneSettings/ShowPathFinding.hpp>
#include <Components/Stats/BaseAction.hpp>
#include <Components/University/Chest.hpp>
#include <Components/University/CorridorBlock.hpp>
#include <Components/University/Lever.hpp>
#include <Components/University/RoomDoor.hpp>
#include <Components/ZOrderValue.hpp>
#include <Events/UpdatePlayerPositionEvent.hpp>
#include <Factory/ParticleFactory.hpp>
#include <Factory/PathfindingFactory.hpp>
#include <Factory/PlayerFactory.hpp>
#include <Factory/ShaderFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <SceneControl/SceneData.hpp>
#include <SceneControl/Scenes/UniversityScene.hpp>
#include <Sprites/FloorMesh.hpp>
#include <Systems/ActionSystem.hpp>
#include <Systems/AnimSystem.hpp>
#include <Systems/BaseSystem.hpp>
#include <Systems/FootstepSystem.hpp>
#include <Systems/InventorySystem.hpp>
#include <Systems/ItemSystem.hpp>
#include <Systems/ParticleSystem.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/PlayerSystem.hpp>
#include <Systems/ProcGen/LevelGenerator.hpp>
#include <Systems/ProcGen/UniversityBuildingGenerator.hpp>
#include <Systems/Render/DebugOverlaySystem.hpp>
#include <Systems/Render/OverlayArbitrationSystem.hpp>
#include <Systems/Render/PauseOverlaySystem.hpp>
#include <Systems/Render/RenderGameSystem.hpp>
#include <Systems/ShaderSystem.hpp>
#include <Systems/Stores/SystemStore.hpp>
#include <Systems/Threats/DrKnoxSystem.hpp>
#include <Systems/Threats/FumeSystem.hpp>
#include <Systems/Threats/NpcSystem.hpp>
#include <Systems/Threats/WatchmanSystem.hpp>
#include <Systems/UniversityApparatusSystem.hpp>
#include <Systems/UniversityLeverSystem.hpp>
#include <Systems/UniversityRoomDoorSystem.hpp>
#include <Systems/UniversitySecretPassageSystem.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

namespace Game::Scene
{

void UniversityScene::on_init()
{
  auto &m_persistent_sys = m_sys.find<Sys::Store::Type::PersistSystem>();
  m_persistent_sys.initialize_component_registry();
  m_persistent_sys.load_state();

  m_scene_data = std::make_shared<SceneData>( "res/scenes/university.json" );

  auto scene_settings_entt = m_reg.create();
  m_reg.emplace_or_replace<Cmp::SceneSettings::CurrentScene>( scene_settings_entt, Cmp::SceneSettings::SceneId::UNIVERSITY );
  m_reg.emplace_or_replace<Cmp::SceneSettings::CollisionDetection>( scene_settings_entt, true );
  m_reg.emplace_or_replace<Cmp::SceneSettings::ShowPathFinding>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::ShowNavmesh>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::FullMapView>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::ShowDebugStats>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::Paused>( scene_settings_entt, Cmp::SceneSettings::Paused::Reason::NONE );
  m_reg.emplace_or_replace<Cmp::SceneSettings::Shaders>( scene_settings_entt, true );
  m_reg.emplace_or_replace<Cmp::SceneSettings::Footsteps>( scene_settings_entt, true, true );
  m_reg.emplace_or_replace<Cmp::SceneSettings::PlayerStartPosition>( scene_settings_entt, m_scene_data->get_player_start_position() );

  // Positions reserved from procgen/algorithmic changes. Must exist before generation starts.
  m_reserved_sm = std::make_shared<PathFinding::SpatialHashGrid>();
  m_item_sm = std::make_shared<PathFinding::SpatialHashGrid>();
  m_sys.find<Sys::Store::Type::ItemSystem>().init( m_reserved_sm, m_item_sm );

  auto &random_level_sys = m_sys.find<Sys::Store::Type::LevelGenerator>();
  random_level_sys.init( m_reserved_sm, m_item_sm );
  random_level_sys.build_scene_from_data( *m_scene_data );
  m_world_tile_sm = Factory::Pathfinding::create_world_tile_grid( m_reg );
  random_level_sys.set_world_tile_sm( m_world_tile_sm );

  auto objective_positions = m_scene_data->levelgen_positions( m_scene_data->objective_tile_id() );
  const auto objective_cells = std::ranges::to<std::vector>( objective_positions | std::views::transform( Utils::Grid::px_to_cell ) );

  auto &building_gen = m_sys.find<Sys::Store::Type::UniversityBuildingGenerator>();
  m_building_sm = std::make_shared<PathFinding::SpatialHashGrid>();
  building_gen.init( m_reserved_sm, m_item_sm, m_world_tile_sm, m_building_sm );
  building_gen.generate( *m_scene_data, objective_cells );

  m_sys.find<Sys::Store::Type::WatchmanSystem>().set_university_spawn_positions( *m_scene_data, *m_building_sm );
  // the steam a running mechanical apparatus fills its room with (Sys::UniversityApparatusSystem)
  m_sys.find<Sys::Store::Type::FumeSystem>().init( m_world_tile_sm );

  const auto [_, map_size_px] = m_scene_data->map_size();
  Factory::Shader::add_steam_vapour( m_sys.find<Sys::Store::Type::ShaderSystem>(), map_size_px );
  // darkness, torchlight and the Watchmen's searchlight cones
  Factory::Shader::add_night_static( m_sys.find<Sys::Store::Type::ShaderSystem>(), map_size_px );
  // a warming up apparatus's room pulsing, over the darkness
  Factory::Shader::add_apparatus_pulse(
      m_sys.find<Sys::Store::Type::ShaderSystem>(),
      Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( m_reg )
  );

  // The visibility mask (Cmp::University::VisibilityMask) is disabled here: the rooms adjoin, so masking alone can't show
  // the parts of a room's walls hidden behind another room's. No mask entity is created, VisibilityMaskRenderSystem isn't
  // updated, and the NightStatic shader isn't given the building grid, so none of it costs a frame.

  // floor the main rooms, utility rooms, corridors and secret passages, each from its own sheet
  const auto floors = std::to_array<std::pair<Sys::SpriteKey, Sprites::FloorType>>(
      { { "sprite.university.floor.room.main", Sprites::FloorType::UniversityMainRoom },
        { "sprite.university.floor.room.utility", Sprites::FloorType::UniversityUtilityRoom },
        { "sprite.university.floor.corridor", Sprites::FloorType::UniversityCorridor },
        { "sprite.university.floor.secretpassage", Sprites::FloorType::UniversitySecretPassage } }
  );
  for ( const auto &[sheet_key, type] : floors )
  {
    auto floor_entity = m_reg.create();
    m_reg.emplace<Sprites::FloorMesh>( floor_entity, random_level_sys.get_void_sm(), m_scene_data, sheet_key, type, m_reg, *m_building_sm );
    m_reg.emplace<Cmp::ZOrderValue>( floor_entity, Sprites::FloorMesh::kZOrder );
  }

  // create navmeshes for pathfinding
  m_generic_npc_navmesh = Factory::Pathfinding::create_npc_navmesh( m_reg );
  m_open_navmesh = Factory::Pathfinding::create_open_navmesh( m_reg );
  m_watchman_navmesh = Factory::Pathfinding::create_university_watchman_navmesh( m_reg, *m_building_sm );
  m_loot_sm = Factory::Pathfinding::create_loot_grid( m_reg );
  reinit_navmesh();

  // Hide the sudden position update/camera pan behind a forced loading screen.
  std::this_thread::sleep_for( std::chrono::seconds( 1 ) );
}

void UniversityScene::on_enter()
{
  SPDLOG_DEBUG( "Entering {}", get_name() );
  m_sound_bank.stop_all();
  m_sound_bank.get_music( "title_music" ).play();

  auto &m_persistent_sys = m_sys.find<Sys::Store::Type::PersistSystem>();
  m_persistent_sys.initialize_component_registry();
  m_persistent_sys.load_state();

  m_sys.find<Sys::Store::Type::RenderGameSystem>().init_world_view();

  // the player is moved through PlayerSystem, which needs this scene's navmeshes to keep them in sync
  reinit_navmesh();

  if ( m_just_spawned )
  {
    Sys::BaseSystem::get_systems_event_queue().trigger(
        Events::UpdatePlayerPositionEvent( Utils::scene_setting<Cmp::SceneSettings::PlayerStartPosition>( m_reg ).position )
    );
    m_just_spawned = false;
    // a key left over from an earlier visit doesn't fit this building's door
    Factory::Player::destroy_inventory( m_reg, "item.theatrekey" );
  }

  // as the village: the university knows the player, so full infamy and every Watchman already out patrolling.
  // After the player is placed, so the spawns avoid the player's cell.
  Utils::Player::get_stats( m_reg ).apply(
      Cmp::BaseAction( Cmp::Stats::Health{}, Cmp::Stats::Fear{}, Cmp::Stats::Despair{}, Cmp::Stats::Infamy{ 100 }, {}, {} )
  );
  m_sys.find<Sys::Store::Type::WatchmanSystem>().spawn_max_watchmen();

  // prevent the player from wandering off before the scene has loaded
  auto &player_dir = Utils::Player::get_direction( m_reg );
  player_dir = Cmp::Direction{ { 0.f, 0.f } };

  // Set the default footstep SFX for this scene
  m_reg.emplace_or_replace<Cmp::Player::Footstep>( Utils::Player::get_entity( m_reg ), Cmp::Player::Footstep::Type::STONE );

  // check if the player inventory has a torch, if so light it up!
  Factory::Particle::add_flame_for_player_inventory_slot( m_reg );
}

void UniversityScene::on_exit()
{
  // never leave the scene paused, e.g. with its sound effects still paused
  m_sys.find<Sys::Store::Type::PauseOverlaySystem>().force_resume();
  SPDLOG_DEBUG( "Exiting {}", get_name() );
  m_sys.find<Sys::Store::Type::FootstepSystem>().stop_footsteps_sound();
  m_sys.find<Sys::Store::Type::UniversityApparatusSystem>().stop_sounds();
  m_reg.clear();

  // Hide the sudden position update/camera pan behind a forced loading screen.
  std::this_thread::sleep_for( std::chrono::seconds( 1 ) );
}

void UniversityScene::do_update( sf::Time dt )
{
  // the pause menu and pausing tooltips pause gameplay: the world is still drawn, but nothing in it advances
  const bool paused = Sys::OverlayArbitrationSystem::active_modal( m_reg ) != Sys::OverlayArbitrationSystem::Modal::NONE;
  const sf::Time world_dt = paused ? sf::Time::Zero : dt;

  if ( not paused )
  {
    m_sys.find<Sys::Store::Type::AnimSystem>().update( dt );
    m_sys.find<Sys::Store::Type::NpcSystem>().update( dt );
    m_sys.find<Sys::Store::Type::WatchmanSystem>().update( dt );
    // after the NPCs have moved: the Watchmen stopped at closed room doors knock on them
    m_sys.find<Sys::Store::Type::UniversityRoomDoorSystem>().update( dt );
    m_sys.find<Sys::Store::Type::DrKnoxSystem>().check_confrontation();
    m_sys.find<Sys::Store::Type::FootstepSystem>().update( dt );
    m_sys.find<Sys::Store::Type::InventorySystem>().update( dt );
    // the digging cooldown (the shovel on secret passage doors) and the dig particles' cleanup
    m_sys.find<Sys::Store::Type::ActionSystem>().update( dt );

    m_sys.find<Sys::Store::Type::PlayerSystem>().update( dt );
    // after everyone has moved: the apparatus damage whoever is in their rooms now
    m_sys.find<Sys::Store::Type::UniversityLeverSystem>().update( dt );
    m_sys.find<Sys::Store::Type::UniversityApparatusSystem>().update( dt );
    // the bomb fuses set against the secret passage doors
    m_sys.find<Sys::Store::Type::UniversitySecretPassageSystem>().update( dt );
    // spread and age the apparatus's steam, and advance its damage ticks for the Player/Npc systems
    m_sys.find<Sys::Store::Type::FumeSystem>().update( dt );
    // walls and closed doors stop particles, e.g. the Watchmen's gunfire
    m_sys.find<Sys::Store::Type::ParticleSystem>().check_collsion( {} );
    m_sys.find<Sys::Store::Type::ParticleSystem>().update( dt );
  }

  // outside the pause check: the night static keeps animating while paused, other shaders freeze (see ShaderSystem::update)
  m_sys.find<Sys::Store::Type::ShaderSystem>().update( dt, paused );
  m_sys.find<Sys::Store::Type::RenderGameSystem>()
      .update_camera( world_dt, m_scene_data->map_size().second, Sys::RenderGameSystem::CameraBounds::ClampToMap );
  m_sys.find<Sys::Store::Type::RenderGameSystem>().render_game( world_dt );
  // HUD, tooltip, grimoire, pause and debug overlays, in one shared ImGui frame. Real dt even while paused, for ImGui.
  m_sys.find<Sys::Store::Type::OverlayArbitrationSystem>().update( dt, world_dt );
}

void UniversityScene::reinit_navmesh()
{
  // Watchmen walk the building floor, minus the authored rooms (see create_university_watchman_navmesh)
  m_sys.find<Sys::Store::Type::NpcSystem>().init(
      Factory::Npc::NavGrids{
          .blocked = m_generic_npc_navmesh,
          .open = m_open_navmesh,
          .plant_permeable = {},
          .paths_only = m_watchman_navmesh,
      },
      nullptr,
      m_loot_sm,
      m_item_sm
  );
  // Watchmen spawn anywhere in the building except the authored rooms
  m_sys.find<Sys::Store::Type::WatchmanSystem>().init( m_item_sm );
  m_sys.find<Sys::Store::Type::ItemSystem>().init( m_reserved_sm, m_item_sm, m_generic_npc_navmesh, nullptr, m_loot_sm );
  m_sys.find<Sys::Store::Type::InventorySystem>()
      .init( m_generic_npc_navmesh, m_player_navmesh, m_reserved_sm, m_item_sm, m_loot_sm, m_ghost_navmesh );
  m_sys.find<Sys::Store::Type::PlayerSystem>().init( m_generic_npc_navmesh, m_player_navmesh, m_open_navmesh );
  // this scene's own grids for shovel melee, otherwise ActionSystem keeps reading the previous scene's
  m_sys.find<Sys::Store::Type::ActionSystem>().init( m_generic_npc_navmesh, m_player_navmesh, m_ghost_navmesh, m_reserved_sm );
  m_sys.find<Sys::Store::Type::UniversityLeverSystem>().init( m_generic_npc_navmesh, m_reserved_sm );
  m_sys.find<Sys::Store::Type::UniversityRoomDoorSystem>().init( m_generic_npc_navmesh, m_reserved_sm );
  m_sys.find<Sys::Store::Type::UniversitySecretPassageSystem>().init( m_generic_npc_navmesh, m_watchman_navmesh, m_reserved_sm, m_building_sm );
  m_sys.find<Sys::Store::Type::UniversityApparatusSystem>().init( m_generic_npc_navmesh, m_reserved_sm );
  m_sys.find<Sys::Store::Type::DebugOverlaySystem>().init( m_generic_npc_navmesh, m_reserved_sm, m_item_sm, nullptr );
}

entt::registry &UniversityScene::registry()
{
  return m_reg;
}

} // namespace Game::Scene
