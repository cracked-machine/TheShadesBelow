#include <Audio/SoundBank.hpp>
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
#include <Components/Shop/Inventory.hpp>
#include <Events/UpdatePlayerPositionEvent.hpp>
#include <Factory/MultiblockFactory.hpp>
#include <Factory/ParticleFactory.hpp>
#include <Factory/PathfindingFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <SceneControl/SceneData.hpp>
#include <SceneControl/Scenes/ShopScene.hpp>
#include <Sprites/FloorMesh.hpp>
#include <Systems/AltarSystem.hpp>
#include <Systems/AnimSystem.hpp>
#include <Systems/BaseSystem.hpp>
#include <Systems/FootstepSystem.hpp>
#include <Components/Stats/BaseAction.hpp>
#include <Systems/InventorySystem.hpp>
#include <Systems/ItemSystem.hpp>
#include <Systems/ParticleSystem.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/PlayerSystem.hpp>
#include <Systems/ProcGen/LevelGenerator.hpp>
#include <Systems/Render/PauseOverlaySystem.hpp>
#include <Systems/Render/DebugOverlaySystem.hpp>
#include <Systems/Render/RenderGameSystem.hpp>
#include <Systems/Render/OverlayArbitrationSystem.hpp>
#include <Systems/ShaderSystem.hpp>
#include <Systems/ShopSystem.hpp>
#include <Systems/Stores/SystemStore.hpp>
#include <Systems/Threats/NpcSystem.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

namespace Game::Scene
{

void ShopScene::on_init()
{
  auto &m_persistent_sys = m_sys.find<Sys::Store::Type::PersistSystem>();
  m_persistent_sys.initialize_component_registry();
  m_persistent_sys.load_state();

  m_scene_data = std::make_shared<SceneData>( "res/scenes/shop.json" );
  m_sys.find<Sys::Store::Type::ShopSystem>().create_shop_inventory();

  auto scene_settings_entt = m_reg.create();
  m_reg.emplace_or_replace<Cmp::SceneSettings::CurrentScene>( scene_settings_entt, Cmp::SceneSettings::SceneId::SHOP );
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
  Sys::PersistSystem::add<Cmp::Persist::PlayerStartPosition>( m_reg, player_start_pos_px );
  SPDLOG_DEBUG( "player_start_pos_px: {},{}", player_start_pos_px.x, player_start_pos_px.y );

  // create the empty game area
  sf::Vector2f player_start_position = Sys::PersistSystem::get<Cmp::Persist::PlayerStartPosition>( m_reg );
  auto player_start_area = Cmp::RectBounds::scaled( player_start_position, Constants::kGridSizePxF, 1.f, Cmp::RectBounds::ScaleAxis::XY );
  // Positions reserved from procgen/algorithmic changes. Must exist before generation starts.
  m_reserved_sm = std::make_shared<PathFinding::SpatialHashGrid>();
  m_item_sm = std::make_shared<PathFinding::SpatialHashGrid>();
  m_sys.find<Sys::Store::Type::ItemSystem>().init( m_reserved_sm, m_item_sm );

  auto &random_level_sys = m_sys.find<Sys::Store::Type::LevelGenerator>();
  random_level_sys.init( m_reserved_sm, m_item_sm );
  random_level_sys.build_scene_from_data( *m_scene_data );

  auto floor_entity = m_reg.create();
  m_reg.emplace<Sprites::FloorMesh>( floor_entity, random_level_sys.get_void_sm(), m_scene_data, "sprite.well.floor" );
  m_reg.emplace<Cmp::ZOrderValue>( floor_entity, Sprites::FloorMesh::kZOrder );

  // create navmeshes for pathfinding
  m_generic_npc_navmesh = Factory::Pathfinding::create_npc_navmesh( m_reg );
  m_open_navmesh = Factory::Pathfinding::create_open_navmesh( m_reg );
  m_loot_sm = Factory::Pathfinding::create_loot_grid( m_reg );
  reinit_navmesh();

  // prevent the player from wandering off before the scene has loaded
  auto &player_dir = Utils::Player::get_direction( m_reg );
  player_dir = Cmp::Direction{ { 0.f, 0.f } };

  // Hide the sudden position update/camera pan behind a forced loading screen.
  std::this_thread::sleep_for( std::chrono::seconds( 1 ) );
}

void ShopScene::on_enter()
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
        Events::UpdatePlayerPositionEvent( sf::Vector2f( Sys::PersistSystem::get<Cmp::Persist::PlayerStartPosition>( m_reg ) ) ) );
    SPDLOG_DEBUG( "player_start_pos_px: {},{}", Utils::Player::get_position( m_reg ).position.x, Utils::Player::get_position( m_reg ).position.y );

    // restore the player between levels; infamy carries over to the next level
    auto &stats = Utils::Player::get_stats( m_reg );
    stats.apply( { Cmp::Stats::Health{ +100 }, Cmp::Stats::Fear{ -100 }, Cmp::Stats::Despair{ -100 }, {}, {}, {} } );
    stats.decay_all_toxidrome( 100 );
    // the between-level refill isn't shown as a popup
    stats.clear_pending();

    m_just_spawned = false;
  }

  // check if the player inventory has a torch, if so light it up!
  Factory::Particle::add_flame_for_player_inventory_slot( m_reg );

  // Set the default footstep SFX for this scene
  m_reg.emplace_or_replace<Cmp::Player::Footstep>( Utils::Player::get_entity( m_reg ), Cmp::Player::Footstep::Type::WOODFLOOR );
}

void ShopScene::on_exit()
{
  // never leave the scene paused, e.g. with its sound effects still paused
  m_sys.find<Sys::Store::Type::PauseOverlaySystem>().force_resume();
  SPDLOG_DEBUG( "Exiting {}", get_name() );
  m_reg.clear();

  m_sys.find<Sys::Store::Type::FootstepSystem>().stop_footsteps_sound();

  // Hide the sudden position update/camera pan behind a forced loading screen.
  std::this_thread::sleep_for( std::chrono::seconds( 1 ) );
}

void ShopScene::do_update( sf::Time dt )
{
  // the pause menu and pausing tooltips pause gameplay: the world is still drawn, but nothing in it advances
  const bool paused = Sys::OverlayArbitrationSystem::active_modal( m_reg ) != Sys::OverlayArbitrationSystem::Modal::NONE;
  const sf::Time world_dt = paused ? sf::Time::Zero : dt;

  if ( not paused )
  {
    m_sys.find<Sys::Store::Type::AnimSystem>().update( dt );
    m_sys.find<Sys::Store::Type::FootstepSystem>().update( dt );
    m_sys.find<Sys::Store::Type::ShopSystem>().check_exit_collision();
    m_sys.find<Sys::Store::Type::ParticleSystem>().update( dt );
    m_sys.find<Sys::Store::Type::InventorySystem>().update( dt );
    m_sys.find<Sys::Store::Type::AltarSystem>().update( dt );

    if ( m_scene_data )
    {
      for ( const auto &[ms_type, pos] : m_scene_data->multiblock_objectlayer() )
      {
        if ( ms_type != "npc.drknox" ) continue;
        if ( m_sys.find<Sys::Store::Type::ShopSystem>().check_shopkeeper_collision( pos ) and not is_overlay_open() ) { open_overlay(); }
        else if ( not m_sys.find<Sys::Store::Type::ShopSystem>().check_shopkeeper_collision( pos ) ) { close_overlay(); }
      }
    }
    else { SPDLOG_WARN( "m_scene_map_data is not initialised" ); }

    m_sys.find<Sys::Store::Type::PlayerSystem>().update( dt );
  }

  // outside the pause check: the night static keeps animating while paused, other shaders freeze (see ShaderSystem::update)
  m_sys.find<Sys::Store::Type::ShaderSystem>().update( dt, paused );
  m_sys.find<Sys::Store::Type::RenderGameSystem>().update_camera( world_dt, m_scene_data->map_size().second );
  m_sys.find<Sys::Store::Type::RenderGameSystem>().render_game( world_dt );
  // HUD, shop, tooltip, grimoire, pause and debug overlays, in one shared ImGui frame. Real dt even while paused, for ImGui.
  m_sys.find<Sys::Store::Type::OverlayArbitrationSystem>().update( dt, world_dt );
}

void ShopScene::open_overlay()
{
  auto inventory_view = m_reg.view<Cmp::Shop::Inventory>().each();
  for ( auto [inventory_entt, inventory_cmp] : inventory_view )
  {
    inventory_cmp.is_enabled = true;
  }
  m_overlay_open = true;
}

void ShopScene::close_overlay()
{
  auto inventory_view = m_reg.view<Cmp::Shop::Inventory>().each();
  for ( auto [inventory_entt, inventory_cmp] : inventory_view )
  {
    inventory_cmp.is_enabled = false;
  }
  m_overlay_open = false;
}

void ShopScene::reinit_navmesh()
{
  m_sys.find<Sys::Store::Type::NpcSystem>().init( Factory::Npc::NavGrids{ .blocked = m_generic_npc_navmesh, .open = m_open_navmesh }, nullptr, m_loot_sm, m_item_sm );
  m_sys.find<Sys::Store::Type::ItemSystem>().init( m_reserved_sm, m_item_sm, m_generic_npc_navmesh, nullptr, m_loot_sm );
  m_sys.find<Sys::Store::Type::InventorySystem>().init( m_generic_npc_navmesh, m_player_navmesh, m_reserved_sm, m_item_sm, m_loot_sm, m_ghost_navmesh );
  m_sys.find<Sys::Store::Type::PlayerSystem>().init( m_generic_npc_navmesh, m_player_navmesh, m_open_navmesh );
  m_sys.find<Sys::Store::Type::DebugOverlaySystem>().init( m_generic_npc_navmesh, m_reserved_sm, m_item_sm, nullptr );
}

entt::registry &ShopScene::registry() { return m_reg; }

} // namespace Game::Scene