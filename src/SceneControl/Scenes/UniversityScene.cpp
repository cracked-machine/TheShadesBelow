#include <Audio/SoundBank.hpp>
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
#include <Components/University/ObjectiveRoom.hpp>
#include <Components/University/Room.hpp>
#include <Components/University/RoomDoor.hpp>
#include <Components/University/UtilityRoom.hpp>
#include <Components/University/VisibilityMask.hpp>
#include <Components/ZOrderValue.hpp>
#include <Events/UpdatePlayerPositionEvent.hpp>
#include <Factory/ParticleFactory.hpp>
#include <Factory/PathfindingFactory.hpp>
#include <Factory/PlayerFactory.hpp>
#include <Factory/ShaderFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <SceneControl/SceneData.hpp>
#include <SceneControl/Scenes/UniversityScene.hpp>
#include <Shaders/NightStaticShader.hpp>
#include <Sprites/FloorMesh.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/AnimSystem.hpp>
#include <Systems/BaseSystem.hpp>
#include <Systems/FootstepSystem.hpp>
#include <Systems/InventorySystem.hpp>
#include <Systems/ItemSystem.hpp>
#include <Systems/ParticleSystem.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PlayerSystem.hpp>
#include <Systems/ProcGen/LevelGenerator.hpp>
#include <Systems/ProcGen/UniversityBuildingGenerator.hpp>
#include <Systems/Render/DebugOverlaySystem.hpp>
#include <Systems/Render/OverlayArbitrationSystem.hpp>
#include <Systems/Render/PauseOverlaySystem.hpp>
#include <Systems/Render/RenderGameSystem.hpp>
#include <Systems/Render/VisibilityMaskRenderSystem.hpp>
#include <Systems/ShaderSystem.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Systems/Stores/SystemStore.hpp>
#include <Systems/Threats/DrKnoxSystem.hpp>
#include <Systems/Threats/NpcSystem.hpp>
#include <Systems/Threats/WatchmanSystem.hpp>
#include <Systems/UniversityLeverSystem.hpp>
#include <Systems/UniversityRoomDoorSystem.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Player.hpp>
#include <Utils/University.hpp>
#include <Utils/Utils.hpp>

#include <algorithm>
#include <optional>
#include <unordered_map>
#include <unordered_set>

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

  // the procedurally generated building: rooms, with corridors (the spawn area among them) in the space between.
  // Before the navmeshes, so they pick up the blocking walls and closed doors.
  const auto [map_size_grid, map_size_px] = m_scene_data->map_size();
  const sf::FloatRect spawn_px = m_scene_data->get_spawn_area_bounds();
  const sf::IntRect spawn_cells{ Utils::Grid::px_to_cell( spawn_px.position ), Utils::Grid::px_to_cell( spawn_px.size ) };
  // the authored rooms (e.g. the final room): generation keeps out of them and links each of their doorways in
  std::vector<sf::Vector2i> objective_cells;
  for ( const auto &pos : m_scene_data->levelgen_positions( m_scene_data->objective_tile_id() ) )
  {
    objective_cells.push_back( Utils::Grid::px_to_cell( pos ) );
  }
  auto &building_gen = m_sys.find<Sys::Store::Type::UniversityBuildingGenerator>();
  m_building_sm = std::make_shared<PathFinding::SpatialHashGrid>();
  building_gen.init( m_reserved_sm, m_item_sm, m_world_tile_sm, m_building_sm );
  building_gen.generate( map_size_grid, spawn_cells, objective_cells );
  m_sys.find<Sys::Store::Type::VisibilityMaskRenderSystem>().set_building_grid( m_building_sm );

  // Watchmen spawn in the corridors and main rooms (not the utility rooms), but not in or right around the spawn area, so none
  // appears on top of the arriving player, nor in the authored rooms, which they never enter. One shut in a room knocks
  // its door down when it picks up the player's trail (see UniversityRoomDoorSystem)
  const sf::IntRect spawn_clear{ spawn_cells.position - sf::Vector2i{ 1, 1 }, spawn_cells.size + sf::Vector2i{ 2, 2 } };
  m_watchman_spawn_positions.clear();
  for ( const sf::Vector2i cell : Utils::Grid::cells( map_size_grid ) )
  {
    const entt::entity structure = Utils::University::structure_at( m_reg, *m_building_sm, cell );
    if ( structure == entt::null or spawn_clear.contains( cell ) or Utils::University::is_objective_at( m_reg, *m_building_sm, cell ) or
         m_reg.all_of<Cmp::University::UtilityRoom>( structure ) )
    {
      continue;
    }
    m_watchman_spawn_positions.push_back( Utils::Grid::cell_to_px( cell ) );
  }

  // nor on top of a lever, chest or room door
  for ( auto [lever_entt, lever_cmp, lever_pos_cmp] : m_reg.view<Cmp::University::Lever, Cmp::Position>().each() )
  {
    std::erase( m_watchman_spawn_positions, lever_pos_cmp.position );
  }
  for ( auto [chest_entt, chest_cmp, chest_pos_cmp] : m_reg.view<Cmp::University::Chest, Cmp::Position>().each() )
  {
    std::erase( m_watchman_spawn_positions, chest_pos_cmp.position );
  }
  for ( auto [door_entt, door_cmp, door_pos_cmp] : m_reg.view<Cmp::University::RoomDoor, Cmp::Position>().each() )
  {
    std::erase( m_watchman_spawn_positions, door_pos_cmp.position );
  }

  // darkness, torchlight and the Watchmen's searchlight cones
  Factory::Shader::add_night_static( m_sys.find<Sys::Store::Type::ShaderSystem>(), map_size_px );
  // so the searchlights of Watchmen in hidden rooms are dimmed with the visibility mask
  if ( auto night = Sys::ShaderSystem::find<Sprites::NightStaticShader>( m_reg, "NightStatic" ) ) { night->get().set_building_grid( m_building_sm ); }
  else { SPDLOG_WARN( "University: no NightStatic shader to give the building grid" ); }

  // hides every region the player is not in: other rooms, and the corridors while in a room
  const auto mask_entt = m_reg.create();
  m_reg.emplace<Cmp::University::VisibilityMask>( mask_entt );
  m_reg.emplace<Cmp::ZOrderValue>( mask_entt, Cmp::University::VisibilityMask::kZOrder );

  // the corridors (and the doorways onto them) are floored with their own sheet, everything else with the rooms'
  auto is_corridor = [&]( sf::Vector2i cell )
  {
    const entt::entity structure = Utils::University::structure_at( m_reg, *m_building_sm, cell );
    return structure != entt::null and m_reg.all_of<Cmp::University::CorridorBlock>( structure );
  };
  // a doorway onto a corridor (a room's, or an authored room's) is floored as corridor; one between two rooms as room
  std::unordered_set<std::size_t> corridor_doorways;
  auto add_corridor_doorway = [&]( const Cmp::University::StructureBase::Doorway &doorway )
  {
    for ( const sf::Vector2i cell : Utils::Grid::cells( doorway.cells ) )
    {
      if ( is_corridor( cell + doorway.outward ) ) corridor_doorways.insert( Utils::Grid::cell_index( cell, static_cast<int>( map_size_grid.x ) ) );
    }
  };
  for ( auto [room_entt, room_cmp] : m_reg.view<Cmp::University::Room>().each() )
  {
    std::ranges::for_each( room_cmp.doorways, add_corridor_doorway );
  }
  for ( auto [room_entt, room_cmp] : m_reg.view<Cmp::University::ObjectiveRoom>().each() )
  {
    std::ranges::for_each( room_cmp.doorways, add_corridor_doorway );
  }
  auto is_corridor_floor = [&]( sf::Vector2i cell )
  { return is_corridor( cell ) or corridor_doorways.contains( Utils::Grid::cell_index( cell, static_cast<int>( map_size_grid.x ) ) ); };
  const Sprites::SpriteSheet &room_sheet = Sys::SpriteStore::instance().get( "sprite.university.floor.room" );
  std::unordered_map<entt::entity, std::size_t> room_tiles;
  // each doorway's room: a doorway between two rooms belongs to the one with the lower id, the one that opened it
  std::unordered_map<std::size_t, entt::entity> doorway_rooms;
  for ( auto [room_entt, room_cmp] : m_reg.view<Cmp::University::Room>().each() )
  {
    for ( const auto &doorway : room_cmp.doorways )
    {
      for ( const sf::Vector2i cell : Utils::Grid::cells( doorway.cells ) )
      {
        const std::size_t key = Utils::Grid::cell_index( cell, static_cast<int>( map_size_grid.x ) );
        auto [it, added] = doorway_rooms.try_emplace( key, room_entt );
        if ( not added and room_cmp.id < m_reg.get<Cmp::University::Room>( it->second ).id ) it->second = room_entt;
      }
    }
  }
  auto room_floor_entity = m_reg.create();
  m_reg.emplace<Sprites::FloorMesh>(
      room_floor_entity,
      random_level_sys.get_void_sm(),
      m_scene_data,
      "sprite.university.floor.room",
      [&]( sf::Vector2i cell ) { return not is_corridor_floor( cell ) and not building_gen.is_hidden_fill( cell ); },
      // each room (the authored room too) is floored with one tile throughout, its doorways between rooms included,
      // picked at random per room
      [&]( sf::Vector2i cell ) -> std::optional<std::size_t>
  {
    entt::entity structure = Utils::University::structure_at( m_reg, *m_building_sm, cell );
    if ( const auto doorway = doorway_rooms.find( Utils::Grid::cell_index( cell, static_cast<int>( map_size_grid.x ) ) );
         doorway != doorway_rooms.end() )
    {
      structure = doorway->second;
    }
    if ( structure == entt::null or not m_reg.any_of<Cmp::University::Room, Cmp::University::ObjectiveRoom>( structure ) ) return std::nullopt;
    auto [it, added] = room_tiles.try_emplace( structure, 0 );
    if ( added ) it->second = room_sheet.get_random_texture_index();
    return it->second;
  }
  );
  m_reg.emplace<Cmp::ZOrderValue>( room_floor_entity, Sprites::FloorMesh::kZOrder );
  auto corridor_floor_entity = m_reg.create();
  m_reg.emplace<Sprites::FloorMesh>(
      corridor_floor_entity,
      random_level_sys.get_void_sm(),
      m_scene_data,
      "sprite.university.floor.corridor",
      is_corridor_floor
  );
  m_reg.emplace<Cmp::ZOrderValue>( corridor_floor_entity, Sprites::FloorMesh::kZOrder );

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

    m_sys.find<Sys::Store::Type::PlayerSystem>().update( dt );
    // walls and closed doors stop particles, e.g. the Watchmen's gunfire
    m_sys.find<Sys::Store::Type::ParticleSystem>().check_collsion( {} );
    m_sys.find<Sys::Store::Type::ParticleSystem>().update( dt );
  }

  // outside the pause check: the night static keeps animating while paused, other shaders freeze (see ShaderSystem::update)
  m_sys.find<Sys::Store::Type::ShaderSystem>().update( dt, paused );
  m_sys.find<Sys::Store::Type::RenderGameSystem>()
      .update_camera( world_dt, m_scene_data->map_size().second, Sys::RenderGameSystem::CameraBounds::ClampToMap );
  m_sys.find<Sys::Store::Type::VisibilityMaskRenderSystem>().update( world_dt );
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
          .paths_only = m_watchman_navmesh,
      },
      nullptr,
      m_loot_sm,
      m_item_sm
  );
  // Watchmen spawn anywhere in the building except the authored rooms
  m_sys.find<Sys::Store::Type::WatchmanSystem>().init( m_watchman_spawn_positions, m_item_sm );
  m_sys.find<Sys::Store::Type::ItemSystem>().init( m_reserved_sm, m_item_sm, m_generic_npc_navmesh, nullptr, m_loot_sm );
  m_sys.find<Sys::Store::Type::InventorySystem>()
      .init( m_generic_npc_navmesh, m_player_navmesh, m_reserved_sm, m_item_sm, m_loot_sm, m_ghost_navmesh );
  m_sys.find<Sys::Store::Type::PlayerSystem>().init( m_generic_npc_navmesh, m_player_navmesh, m_open_navmesh );
  m_sys.find<Sys::Store::Type::UniversityLeverSystem>().init( m_generic_npc_navmesh, m_reserved_sm );
  m_sys.find<Sys::Store::Type::UniversityRoomDoorSystem>().init( m_generic_npc_navmesh, m_reserved_sm );
  m_sys.find<Sys::Store::Type::DebugOverlaySystem>().init( m_generic_npc_navmesh, m_reserved_sm, m_item_sm, nullptr );
}

entt::registry &UniversityScene::registry()
{
  return m_reg;
}

} // namespace Game::Scene
