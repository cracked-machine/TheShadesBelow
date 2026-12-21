#include <Audio/SoundBank.hpp>
#include <Components/AnimData.hpp>
#include <Components/Crypt/BuildingMultiBlock.hpp>
#include <Components/Crypt/BuildingSegment.hpp>
#include <Components/Crypt/Chest.hpp>
#include <Components/Crypt/EnteredDoor.hpp>
#include <Components/Crypt/Entrance.hpp>
#include <Components/Crypt/Lever.hpp>
#include <Components/Crypt/ObjectiveMultiBlock.hpp>
#include <Components/Crypt/PassageBlock.hpp>
#include <Components/Crypt/PassageSpikeTrap.hpp>
#include <Components/Crypt/RoomClosed.hpp>
#include <Components/Crypt/RoomEnd.hpp>
#include <Components/Crypt/RoomLavaPit.hpp>
#include <Components/Crypt/RoomLavaPitCell.hpp>
#include <Components/Crypt/RoomOpen.hpp>
#include <Components/Crypt/RoomStart.hpp>
#include <Components/Crypt/RottenWall.hpp>
#include <Components/Crypt/Whirlpool.hpp>
#include <Components/Direction.hpp>
#include <Components/Exit.hpp>
#include <Components/FootStepAlpha.hpp>
#include <Components/FootStepTimer.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Obstacle.hpp>
#include <Components/ObstacleCap.hpp>
#include <Components/Particle/LavaFireballParticleSprite.hpp>
#include <Components/Persistent/CobwebSlowFactor.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Player/HazardBalance.hpp>
#include <Components/Player/NoPath.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/RectBounds.hpp>
#include <Components/SceneSettings/CollisionDetection.hpp>
#include <Components/SceneSettings/CurrentScene.hpp>
#include <Components/SceneSettings/PlayerStartPosition.hpp>
#include <Components/Stats/BaseAction.hpp>
#include <Components/Stats/PlayerStats.hpp>
#include <Components/UUID.hpp>
#include <Components/Wall.hpp>
#include <Components/WorldTile.hpp>
#include <Components/ZOrderValue.hpp>
#include <Events/CreateItemEvent.hpp>
#include <Events/CreateLootEvent.hpp>
#include <Events/CreateNpcEvent.hpp>
#include <Events/CrowDeliveryEvent.hpp>
#include <Events/CryptRoomEvent.hpp>
#include <Events/DestroyNpcEvent.hpp>
#include <Events/PlayerMortalityEvent.hpp>
#include <Factory/BombFactory.hpp>
#include <Factory/CryptFactory.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <Factory/ParticleFactory.hpp>
#include <Factory/PlayerFactory.hpp>
#include <PathFinding/AStar.hpp>
#include <SceneControl/Events/SceneManagerEvent.hpp>
#include <SceneControl/Scenes/CryptScene.hpp>
#include <Shaders/ScreenShudderShader.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/Crypt/Variants/CryptLayoutParams.hpp>
#include <Systems/Crypt/Variants/CryptVariant.hpp>
#include <Systems/CryptSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Threats/AttractorSystem.hpp>
#include <Systems/Render/RenderSystem.hpp>
#include <Systems/ShaderSystem.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Systems/Stores/StoreKey.hpp>
#include <Utils/Cardinal.hpp>
#include <Utils/Collision.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Crypt.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Optimizations.hpp>
#include <Utils/Player.hpp>
#include <Utils/Random.hpp>
#include <Utils/Utils.hpp>

#include <SFML/Audio/Sound.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>
#include <Systems/Stores/ItemStore.hpp>
#include <algorithm>
#include <array>
#include <limits>
#include <entt/entity/fwd.hpp>
#include <stdexcept>

namespace Game::Sys
{

namespace
{
//! @brief The items the crypt objective can drop: one is picked at random (see ItemStore::pick_item).
constexpr const char *kObjectiveItems = "item.preservedjar*";
} // namespace

void CryptSystem::update( sf::Time dt )
{
  if ( Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::GRAVEYARD ) )
  {
    update_mb_zorder<Cmp::Crypt::BuildingMultiBlock, Cmp::Crypt::BuildingSegment>();
    check_entrance_collision();
    unlock_crypt_door();
  }
  else
  {

    if ( m_variant ) m_variant->update( dt );

    check_exit_collision();

    // check collisions with lava pit/spike traps. Collision detection off (F1) only spares the player: the spikes
    // still kill NPCs
    const bool player_collisions = Utils::scene_setting<Cmp::SceneSettings::CollisionDetection>( reg() ).enabled;
    if ( player_collisions ) check_lava_pit_collision();
    check_spike_trap_collision( player_collisions );

    check_lever_activation();
    //! TODO should these be BEFORE we check for collisions above?
    check_lava_pit_activation_by_proximity();
    do_lava_pit_animation( dt );
    check_spike_trap_activation_by_proximity( dt );
  }
}

void CryptSystem::on_player_action( Events::PlayerActionEvent &event )
{
  if ( Utils::Player::get_mortality( reg() ).state == Cmp::Player::Mortality::State::DEAD ) return;

  if ( event.action == Events::PlayerActionEvent::GameActions::ACTIVATE ) check_objective_activation( event.action );
  if ( event.action == Events::PlayerActionEvent::GameActions::ACTIVATE ) check_chest_activation( event.action );
  if ( event.action == Events::PlayerActionEvent::GameActions::ACTIVATE ) request_cryptkey_delivery();
}

void CryptSystem::request_cryptkey_delivery()
{
  auto [_, inventory_type, _] = Utils::Player::get_inventory( reg() );
  if ( inventory_type == "item.cryptkey" ) return;

  // Player can't intersect with a closed crypt door so expand their hitbox to facilitate collision detection
  auto player_hitbox = Cmp::RectBounds::scaled( Utils::Player::get_position( reg() ), 5.f );
  for ( auto [door_entity, cryptdoor_cmp, door_pos_cmp] : reg().view<Cmp::Crypt::Entrance, Cmp::Position>().each() )
  {
    if ( cryptdoor_cmp.is_open() or not player_hitbox.findIntersection( door_pos_cmp ) ) continue;
    // NpcSystem ignores this if the key is in view or already on its way
    get_systems_event_queue().enqueue( Events::CrowDeliveryEvent( "item.cryptkey" ) );
    return;
  }
}

void CryptSystem::on_room_event( Events::CryptRoomEvent &event )
{
  if ( Utils::Player::get_mortality( reg() ).state == Cmp::Player::Mortality::State::DEAD ) return;

  if ( not m_variant ) return;

  if ( event.type == Events::CryptRoomEvent::Type::SHUFFLE_PASSAGES ) { m_variant->shuffle(); }
  else if ( event.type == Events::CryptRoomEvent::Type::FINAL_PASSAGE ) { m_variant->unlock_objective(); }
  else if ( event.type == Events::CryptRoomEvent::Type::EXIT_ALL_PASSAGES ) { m_variant->unlock_exit(); }
}

void CryptSystem::on_item_picked_up_event( const Events::ItemPickedUpEvent &event )
{
  // only the crypt objective's jar unlocks the exit; a jar carried into the graveyard does nothing
  if ( not m_variant or not std::ranges::contains( Sys::ItemStore::instance().get_item_matches( kObjectiveItems ), event.m_item ) ) return;
  if ( not Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::CRYPT ) ) return;

  m_sound_bank.get_effect( "secret" ).play();
  Utils::Player::get_stats( reg() ).apply( { {}, {}, {}, Cmp::Stats::Infamy{ 30 }, {}, {} } );
  get_systems_event_queue().trigger( Events::CryptRoomEvent( Events::CryptRoomEvent::Type::EXIT_ALL_PASSAGES ) );
}

void CryptSystem::check_entrance_collision()
{
  // no scene transitions mid-flight - the player must land and walk in
  if ( Utils::Player::is_flying( reg() ) ) return;
  auto player_pos = Utils::Player::get_position( reg() );
  auto door_view = reg().view<Cmp::Crypt::Entrance, Cmp::Position>();
  const auto view_bounds = Utils::calculate_view_bounds( RenderSystem::get_world_view() );

  for ( auto [door_entity, door_cmp, door_pos_cmp] : door_view.each() )
  {
    if ( not door_cmp.is_open() ) continue;

    // optimize: skip if not visible
    if ( not Utils::is_visible_in_view( view_bounds, door_pos_cmp ) ) continue;

    // shrink entrance bounds slightly for better UX
    auto decreased_entrance_bounds = Cmp::RectBounds::scaled( door_pos_cmp.position, door_pos_cmp.size, 0.1f, Cmp::RectBounds::ScaleAxis::XY );

    if ( not player_pos.findIntersection( decreased_entrance_bounds.getBounds() ) ) continue;
    m_scenemanager_event_dispatcher.enqueue<Events::SceneManagerEvent>( Events::SceneManagerEvent::Type::ENTER_CRYPT );
    // lock this door again when the player comes back out, see lock_entered_crypt_doors()
    reg().emplace_or_replace<Cmp::Crypt::EnteredDoor>( door_entity );

    auto [_, inventory_slot_type, _] = Utils::Player::get_inventory( reg() );

    Factory::Player::remove_player_last_graveyard_pos( reg() );
    Cmp::Position last_known_pos(
        {
            door_pos_cmp.position.x,
            door_pos_cmp.position.y + Constants::kGridSizePxF.y,
        },
        Constants::kGridSizePxF );
    SPDLOG_INFO( "Last known graveyard position {}, {}", last_known_pos.position.x, last_known_pos.position.y );
    Factory::Player::add_player_last_graveyard_pos( reg(), last_known_pos );
    break;
  }
}

void CryptSystem::check_exit_collision()
{
  auto player_pos = Utils::Player::get_position( reg() );
  auto door_view = reg().view<Cmp::Exit, Cmp::Position>();
  const auto view_bounds = Utils::calculate_view_bounds( RenderSystem::get_world_view() );

  for ( auto [door_entity, door_pos_cmp] : door_view.each() )
  {
    // optimize: skip if not visible
    if ( !Utils::is_visible_in_view( view_bounds, door_pos_cmp ) ) continue;

    auto decreased_entrance_bounds = Cmp::RectBounds::scaled( door_pos_cmp.position, door_pos_cmp.size, 0.1f,
                                                              Cmp::RectBounds::ScaleAxis::XY ); // shrink entrance bounds slightly for better UX

    if ( not player_pos.findIntersection( decreased_entrance_bounds.getBounds() ) ) continue;

    m_scenemanager_event_dispatcher.enqueue<Events::SceneManagerEvent>( Events::SceneManagerEvent::Type::EXIT_CRYPT );
  }
}

void CryptSystem::unlock_crypt_door()
{

  auto player_pos_cmp = Utils::Player::get_position( reg() );
  auto cryptdoor_view = reg().view<Cmp::Crypt::Entrance, Cmp::Position>();

  auto [_, inventory_type, _] = Utils::Player::get_inventory( reg() );
  if ( inventory_type != "item.cryptkey" ) return;

  const auto view_bounds = Utils::calculate_view_bounds( RenderSystem::get_world_view() );
  for ( auto [door_entity, cryptdoor_cmp, door_pos_cmp] : cryptdoor_view.each() )
  {
    // optimize: skip if not visible
    if ( !Utils::is_visible_in_view( view_bounds, door_pos_cmp ) ) continue;

    // Player can't intersect with a closed crypt door so expand their hitbox to facilitate collision detection
    auto player_hitbox = Cmp::RectBounds::scaled( player_pos_cmp, 5.f );
    if ( not player_hitbox.findIntersection( door_pos_cmp ) ) continue;

    // Crypt door is already opened
    if ( cryptdoor_cmp.is_open() )
    {
      // Set the z-order value
      auto crypt_entt = find_intersecting_multiblock( door_pos_cmp );
      if ( crypt_entt != entt::null )
      {
        auto &crypt_cmp = reg().get<Cmp::Crypt::BuildingMultiBlock>( crypt_entt );
        reg().emplace_or_replace<Cmp::ZOrderValue>( crypt_entt, crypt_cmp.position.y - 16.f );
        if ( reg().any_of<Cmp::Player::NoPath>( crypt_entt ) )
        {
          SPDLOG_DEBUG( "CryptDoor is open" );
          reg().remove<Cmp::Player::NoPath>( crypt_entt );
        }
      }
      continue;
    }
    {
      // Set the z-order value
      auto crypt_entt = find_intersecting_multiblock( door_pos_cmp );
      if ( crypt_entt != entt::null )
      {
        auto &crypt_cmp = reg().get<Cmp::Crypt::BuildingMultiBlock>( crypt_entt );
        reg().emplace_or_replace<Cmp::ZOrderValue>( crypt_entt, crypt_cmp.position.y + 16.f );
      }
    }

    if ( auto shudder = Sys::ShaderSystem::find<Sprites::ScreenShudderShader>( reg(), "ScreenShudder" ) )
      shudder->get().trigger( /*duration=*/sf::seconds( 1.5f ), /*amplitude=*/3.f, /*frequency=*/16.f );

    // unlock the crypt door
    SPDLOG_DEBUG( "Player unlocked a crypt door at ({}, {})", door_pos_cmp.position.x, door_pos_cmp.position.y );
    Factory::Player::destroy_inventory( reg(), "item.cryptkey" );

    // player_key_count->decrement_count( 1 );
    m_sound_bank.get_effect( "crypt_open" ).play();
    cryptdoor_cmp.set_is_open( true );
    reg().remove<Cmp::Player::NoPath>( door_entity );

    // make doorway non-solid and lower z-order so player walks over it
    reg().emplace_or_replace<Cmp::Crypt::BuildingSegment>( door_entity, Cmp::Crypt::BuildingSegment( false ) );

    // find the crypt multi-block this door belongs to and update the sprite
    auto crypt_view = reg().view<Cmp::Crypt::BuildingMultiBlock, Cmp::AnimData>();
    for ( auto [crypt_entity, crypt_cmp, anim_cmp] : crypt_view.each() )
    {
      if ( not door_pos_cmp.findIntersection( crypt_cmp ) ) continue;
      anim_cmp.m_sprite_type = "sprite.graveyard.crypt.opened";

      SPDLOG_DEBUG( "Updated crypt multi-block sprite to open state at ({}, {})", crypt_cmp.position.x, crypt_cmp.position.y );
      break;
    }
  }
}

void CryptSystem::lock_entered_crypt_doors()
{
  // collect first: close_crypt_door() replaces components on the door entities
  std::vector<entt::entity> entered_doors;
  for ( auto [door_entity, door_cmp, door_pos_cmp] : reg().view<Cmp::Crypt::Entrance, Cmp::Crypt::EnteredDoor, Cmp::Position>().each() )
  {
    entered_doors.push_back( door_entity );
  }

  for ( auto door_entity : entered_doors )
  {
    close_crypt_door( door_entity, reg().get<Cmp::Position>( door_entity ) );
    reg().remove<Cmp::Crypt::EnteredDoor>( door_entity );
  }
}

void CryptSystem::close_crypt_door( entt::entity door_entity, const Cmp::Position &door_pos_cmp )
{
  SPDLOG_DEBUG( "Locking crypt door at ({}, {})", door_pos_cmp.position.x, door_pos_cmp.position.y );
  reg().get<Cmp::Crypt::Entrance>( door_entity ).set_is_open( false );

  // make the doorway solid again so the player can't walk through it
  reg().emplace_or_replace<Cmp::Crypt::BuildingSegment>( door_entity, Cmp::Crypt::BuildingSegment( true ) );
  reg().emplace_or_replace<Cmp::Player::NoPath>( door_entity );

  // find the crypt multi-block this door belongs to and restore the closed sprite
  auto crypt_view = reg().view<Cmp::Crypt::BuildingMultiBlock, Cmp::AnimData>();
  for ( auto [crypt_entity, crypt_cmp, anim_cmp] : crypt_view.each() )
  {
    if ( not door_pos_cmp.findIntersection( crypt_cmp ) ) continue;
    anim_cmp.m_sprite_type = "sprite.graveyard.crypt.closed";
    break;
  }
}

void CryptSystem::check_objective_activation( Events::PlayerActionEvent::GameActions action )
{
  if ( action != Events::PlayerActionEvent::GameActions::ACTIVATE ) return;

  auto player_pos_cmp = Utils::Player::get_position( reg() );
  auto player_hitbox = Cmp::RectBounds::scaled( player_pos_cmp.position, Constants::kGridSizePxF, 1.5f );

  for ( auto [objective_entity, objective_cmp] : reg().view<Cmp::Crypt::ObjectiveMultiBlock>().each() )
  {
    // did we already get the jar from this objective?
    if ( objective_cmp.get_activation_count() >= objective_cmp.get_activation_threshold() ) continue;

    if ( player_hitbox.findIntersection( objective_cmp ) )
    {
      // drop a random preserved jar on a free cell beside the objective, at most once per objective. It is the player's
      // reward, so it goes straight into an empty slot if items.json "auto_pickup" allows (else it stays on the ground)
      const Cmp::Position objective_bounds( objective_cmp.position, objective_cmp.size );
      get_systems_event_queue().trigger( Events::CreateItemEvent( objective_bounds, Sys::ItemStore::instance().pick_item( kObjectiveItems ),
                                                                  "drop_loot", 0.f, /*spawn_nearby=*/true,
                                                                  /*max_instances=*/1, objective_entity, {}, /*sting=*/false,
                                                                  /*player_reward=*/true ) );
      objective_cmp.increment_activation_count();
      SPDLOG_DEBUG( "Player activated crypt objective." );

      const auto &ms = Sys::SpriteStore::instance().get( "sprite.crypt.objective.opened" );
      reg().emplace_or_replace<Cmp::AnimData>( objective_entity, Cmp::AnimData::Config{ .sprite_type = ms.type(), .enabled = true } );
    }
  }
}

void CryptSystem::check_lever_activation()
{
  if ( not m_variant ) return;

  auto player_view = reg().view<Cmp::Player::Character, const Cmp::Position>();
  auto lever_view = reg().view<Cmp::Crypt::Lever, Cmp::Position>();

  bool lever_activated = false;
  for ( auto [pc_entity, player_cmp, player_pos_cmp] : player_view.each() )
  {
    auto player_hitbox = Cmp::RectBounds::scaled( player_pos_cmp.position, Constants::kGridSizePxF, 0.5f );
    for ( auto [lever_entt, lever_cmp, lever_pos_cmp] : lever_view.each() )
    {
      // prevent player from spamming lever twice
      if ( lever_cmp.isEnabled() ) { continue; }
      if ( not player_hitbox.findIntersection( lever_pos_cmp ) ) { continue; }
      lever_cmp.setEnabled( true );
      lever_activated = true;

      // clang-format off
      reg().emplace_or_replace<Cmp::AnimData>( lever_entt, Cmp::AnimData::Config{
            .sprite_type = "sprite.crypt.switch",
            .frame_index_offset = 1,
            .enabled = true
      });
      // clang-format on

      m_sound_bank.get_effect( "crypt_lever_open" ).play();
      SPDLOG_DEBUG( "Lever enabled at {},{}", lever_pos_cmp.position.x, lever_pos_cmp.position.y );
    }
  }

  // the variant may shuffle/unlock, which creates and destroys levers and positions, so it must not run while the views
  // above are being iterated
  if ( lever_activated ) m_variant->on_lever_activated();
}

void CryptSystem::check_chest_activation( Events::PlayerActionEvent::GameActions action )
{
  if ( action != Events::PlayerActionEvent::GameActions::ACTIVATE ) return;

  auto pc_pos_cmp = Utils::Player::get_position( reg() );
  auto player_hitbox = Cmp::RectBounds::scaled( pc_pos_cmp.position, Constants::kGridSizePxF, 1.5f );

  auto chest_view = reg().view<Cmp::Crypt::Chest, Cmp::Position, Cmp::AnimData>();
  for ( auto [chest_entt, chest_cmp, chest_pos_cmp, chest_anim_cmp] : chest_view.each() )
  {
    // prevent player from spamming chest twice
    if ( chest_cmp.open ) continue;
    if ( not player_hitbox.findIntersection( chest_pos_cmp ) ) continue;

    chest_cmp.open = true;
    chest_anim_cmp.m_enabled = true;
    m_sound_bank.get_effect( "crypt_chest_open" ).play();

    // no source entity: PassageSystem destroys chests on reshuffle, which must not take the gold with them
    get_systems_event_queue().trigger( Events::CreateLootEvent( "sprite.crypt.loot.gold", chest_pos_cmp, 0, entt::null, "drop_loot" ) );
  }
}

void CryptSystem::create_room_borders( const Factory::Obstacle::UUIDEntityMap &uuid_map )
{
  auto reserved_sm = m_reserved_sm.lock();
  auto add_borders_for_room = [&]<typename Component>( Component &room_cmp, RoomWallType room_wall_type )
  {
    for ( auto &[pos_entt, pos_cmp] : room_cmp.m_border_position_list )
    {
      if ( not reg().valid( pos_entt ) ) continue;
      auto *anim_data = reg().try_get<Cmp::AnimData>( pos_entt );
      if ( anim_data and anim_data->m_sprite_type.contains( ".main" ) )
      {
        Factory::Obstacle::remove_obstacle( reg(), pos_entt, Factory::Obstacle::DeleteExtras::Yes, uuid_map, reserved_sm );
        decorate_interior_wall( pos_entt, pos_cmp, room_wall_type );
      }
      if ( PathFinding::SpatialHashGridSharedPtr pathfinding_navmesh = m_npc_navmesh.lock() ) pathfinding_navmesh->remove( pos_entt, pos_cmp );
    }
  };

  for ( auto [closed_room_entt, closed_room_cmp] : reg().view<Cmp::Crypt::RoomClosed>().each() )
    add_borders_for_room( closed_room_cmp, RoomWallType::INTERIOR );

  for ( auto [open_room_entt, open_room_cmp] : reg().view<Cmp::Crypt::RoomOpen>().each() )
    add_borders_for_room( open_room_cmp, RoomWallType::BORDER );
}

void CryptSystem::gen_crypt_initial_interior()
{
  SPDLOG_DEBUG( "Generating crypt interior obstacles." );

  // Snapshot the pre-existing reservations (walls/spawn/exit/markers from build_scene_from_data)
  // rather than checking the live grid: decorate_interior_wall() below reserves a *different*
  // position for each wall's cap sprite (one tile above the wall), and checking the live grid
  // here would let one wall's cap phantom-reserve an unrelated, still-undecided tile - including
  // genuinely open room floor - leaving it permanently marked reserved despite never being walled.
  // Wall sprites (Cmp::Wall) are deliberately ignored: they may be placed cosmetically over open levelgen cells,
  // so only the levelgen layer decides the exterior wall area (levelgen wall cells have no world position entity).
  auto reserved_sm = m_reserved_sm.lock();
  PathFinding::SpatialHashGrid pre_existing_reserved;
  if ( reserved_sm ) pre_existing_reserved = *reserved_sm;
  // world items (e.g. the crypt key) aren't structures, but must never be walled in
  auto item_sm = m_item_sm.lock();

  auto position_view = reg().view<Cmp::Position>( entt::exclude<Cmp::Player::Character> );
  for ( auto [pos_entt, pos_cmp] : position_view.each() )
  {
    // cosmetic wall sprites never become obstacles
    if ( reg().all_of<Cmp::Wall>( pos_entt ) ) continue;
    const auto reserved = pre_existing_reserved.at( pos_cmp );
    const bool reserved_by_non_wall = std::ranges::any_of( reserved, [&]( entt::entity e )
    { return not reg().valid( e ) or not reg().all_of<Cmp::Wall>( e ); } );
    if ( reserved_by_non_wall ) continue;
    if ( item_sm and not item_sm->at( pos_cmp ).empty() ) continue;
    bool add_interior_wall = true;
    for ( auto [start_room_entity, start_room_cmp] : reg().view<Cmp::Crypt::RoomStart>().each() )
    {
      if ( pos_cmp.findIntersection( start_room_cmp ) ) add_interior_wall = false;
    }
    for ( auto [end_room_entity, end_room_cmp] : reg().view<Cmp::Crypt::RoomEnd>().each() )
    {
      if ( pos_cmp.findIntersection( end_room_cmp ) ) add_interior_wall = false;
    }
    for ( auto [open_room_entity, open_room_cmp] : reg().view<Cmp::Crypt::RoomOpen>().each() )
    {
      if ( pos_cmp.findIntersection( open_room_cmp ) ) add_interior_wall = false;
    }

    if ( add_interior_wall ) { decorate_interior_wall( pos_entt, pos_cmp, RoomWallType::INTERIOR ); }
  }
}

void CryptSystem::create_initial_closed_rooms( sf::Vector2u map_grid_size, const Crypt::LayoutParams &params )
{
  const auto &grid_square_size = Constants::kGridSizePxF;
  const int min_room_width = params.min_room_w;
  const int min_room_height = params.min_room_h;
  const int max_room_width = params.max_room_w;
  const int max_room_height = params.max_room_h;
  const int max_distance_between_rooms = params.min_room_spacing;
  const int max_attempts = params.max_attempts;

  auto reserved_sm = m_reserved_sm.lock();
  auto item_sm = m_item_sm.lock();

  int room_count = 0;
  int current_attempt = 0;
  while ( room_count < params.room_count )
  {

    int room_width = Cmp::RandomInt{ min_room_width, max_room_width }.gen();
    int room_height = Cmp::RandomInt{ min_room_height, max_room_height }.gen();
    auto [_, pos] = Utils::Rnd::get_random_position( reg(), {}, Utils::Rnd::ExcludePack<>{}, 0 );
    sf::Vector2f new_room_size( static_cast<float>( room_width ) * grid_square_size.x, static_cast<float>( room_height ) * grid_square_size.y );
    Cmp::Crypt::RoomClosed new_room( pos.position, new_room_size );
    SPDLOG_DEBUG( "Generated new room at ({}, {}) size ({}, {})", new_room.position.x, new_room.position.y, new_room.size.x, new_room.size.y );

    auto is_min_distance_ok = [&]( const Cmp::Crypt::RoomClosed &existing_room, const Cmp::Crypt::RoomClosed &new_room ) -> bool
    {
      float distance_x = std::max( 0.f, std::max( existing_room.position.x - ( new_room.position.x + new_room.size.x ),
                                                  new_room.position.x - ( existing_room.position.x + existing_room.size.x ) ) );
      float distance_y = std::max( 0.f, std::max( existing_room.position.y - ( new_room.position.y + new_room.size.y ),
                                                  new_room.position.y - ( existing_room.position.y + existing_room.size.y ) ) );
      float distance = std::sqrt( ( distance_x * distance_x ) + ( distance_y * distance_y ) );
      return distance >= static_cast<float>( max_distance_between_rooms ) * grid_square_size.x;
    };

    auto check_collision = [&]( const auto &existing_object ) -> bool
    { return new_room.findIntersection( existing_object ) || not is_min_distance_ok( existing_object, new_room ); };

    bool overlaps_existing = false;

    // make sure new_room area does not fall outside map_grid_size
    if ( not Utils::is_in_bounds( new_room.position, new_room.size, map_grid_size ) ) { overlaps_existing = true; }

    // make sure the room's origin doesn't land on an already-reserved position (walls, markers, etc.)
    if ( not overlaps_existing && reserved_sm && not reserved_sm->at( pos ).empty() ) { overlaps_existing = true; }
    if ( not overlaps_existing && item_sm && not item_sm->at( pos ).empty() ) { overlaps_existing = true; }

    // check for intersection with existing rooms
    if ( not overlaps_existing )
    {
      auto room_view = reg().view<Cmp::Crypt::RoomClosed>();
      for ( auto [existing_entity, existing_room] : room_view.each() )
      {
        if ( check_collision( existing_room ) )
        {
          overlaps_existing = true;
          break;
        }
      }
    }

    // check for intersection with walls
    if ( not overlaps_existing )
    {
      auto wall_view = reg().view<Cmp::Wall, Cmp::Position>();
      for ( auto [wall_entity, wall_cmp, wall_pos_cmp] : wall_view.each() )
      {
        if ( check_collision( wall_pos_cmp ) )
        {
          overlaps_existing = true;
          break;
        }
      }
    }

    // check for intersection with start room
    if ( not overlaps_existing )
    {
      auto start_room_view = reg().view<Cmp::Crypt::RoomStart>();
      for ( auto [start_room_entity, start_room_cmp] : start_room_view.each() )
      {
        if ( check_collision( start_room_cmp ) )
        {
          overlaps_existing = true;
          break;
        }
      }
    }

    // check for intersection with end room
    if ( not overlaps_existing )
    {
      auto end_room_view = reg().view<Cmp::Crypt::RoomEnd>();
      for ( auto [end_room_entity, end_room_cmp] : end_room_view.each() )
      {
        if ( check_collision( end_room_cmp ) )
        {
          overlaps_existing = true;
          break;
        }
      }
    }

    // now check the result
    if ( not overlaps_existing )
    {
      auto new_room_entt = reg().create();

      float room_left = new_room.position.x;
      float room_right = new_room.position.x + new_room.size.x;
      float room_top = new_room.position.y;
      float room_bottom = new_room.position.y + new_room.size.y;

      sf::FloatRect border_area(
          sf::Vector2f{ room_left - Constants::kGridSizePxF.x, room_top - Constants::kGridSizePxF.y },
          sf::Vector2f{ new_room.size.x + ( Constants::kGridSizePxF.x * 2.f ), new_room.size.y + ( Constants::kGridSizePxF.y * 2.f ) } );

      for ( auto [pos_entt, pos_cmp] : reg().view<Cmp::Position>().each() )
      {
        if ( reserved_sm && not reserved_sm->at( pos_cmp ).empty() ) continue;
        if ( item_sm && not item_sm->at( pos_cmp ).empty() ) continue;
        if ( reg().any_of<Cmp::FootStepTimer, Cmp::FootStepAlpha, Cmp::Direction>( pos_entt ) ) continue;
        if ( reg().any_of<Cmp::Wall, Cmp::Exit>( pos_entt ) ) continue;

        // interior positions
        if ( pos_cmp.findIntersection( new_room ) ) { new_room.m_position_list.emplace_back( pos_entt, pos_cmp ); }
        // border positions (1-tile ring outside the room, excluding interior)
        else if ( border_area.contains( pos_cmp.position ) )
        {
          bool is_border = false;
          if ( pos_cmp.position.x == room_left - Constants::kGridSizePxF.x && pos_cmp.position.y >= room_top - Constants::kGridSizePxF.y &&
               pos_cmp.position.y <= room_bottom )
          {
            is_border = true;
          }
          else if ( pos_cmp.position.x == room_right && pos_cmp.position.y >= room_top - Constants::kGridSizePxF.y &&
                    pos_cmp.position.y <= room_bottom )
          {
            is_border = true;
          }
          else if ( pos_cmp.position.y == room_top - Constants::kGridSizePxF.y && pos_cmp.position.x >= room_left - Constants::kGridSizePxF.x &&
                    pos_cmp.position.x <= room_right )
          {
            is_border = true;
          }
          else if ( pos_cmp.position.y == room_bottom && pos_cmp.position.x >= room_left - Constants::kGridSizePxF.x &&
                    pos_cmp.position.x <= room_right )
          {
            is_border = true;
          }
          if ( is_border ) { new_room.m_border_position_list.emplace_back( pos_entt, pos_cmp ); }
        }
      }

      reg().emplace<Cmp::Crypt::RoomClosed>( new_room_entt, std::move( new_room ) );
      room_count++;
    }
    else
    {
      SPDLOG_DEBUG( "New room overlaps existing room, discarded. ({}/{})", current_attempt, max_attempts );
      current_attempt++;
    }
    if ( current_attempt >= max_attempts )
    {
      SPDLOG_WARN( "Max attempts reached when generating crypt rooms, stopping." );
      return;
    }
  }

  SPDLOG_DEBUG( "Total rooms: {}", room_count );
  // Currently no special logic needed; placeholder for future use
}

void CryptSystem::create_end_room()
{
  // the end room follows the objective wherever it was placed in the scene's multiblock layer
  auto objective_view = reg().view<Cmp::Crypt::ObjectiveMultiBlock>();
  if ( objective_view.front() == entt::null )
    throw std::runtime_error( "CryptSystem::create_end_room - Unable to get Cmp::Crypt::ObjectiveMultiBlock" );
  const sf::FloatRect objective_bounds = reg().get<Cmp::Crypt::ObjectiveMultiBlock>( objective_view.front() );

  // cover the objective plus a 2-tile approach area below it
  auto end_room_entity = reg().create();
  reg().emplace_or_replace<Cmp::Crypt::RoomEnd>(
      end_room_entity, objective_bounds.position,
      sf::Vector2f{ objective_bounds.size.x, objective_bounds.size.y + ( Constants::kGridSizePxF.y * 2.f ) } );
}

/// PRIVATE FUNCTIONS

Factory::Obstacle::UUIDEntityMap CryptSystem::build_non_obstacle_uuid_map()
{
  Factory::Obstacle::UUIDEntityMap uuid_map;
  for ( auto [e, uuid] : reg().view<Cmp::UUID>().each() )
    if ( not reg().all_of<Cmp::Obstacle>( e ) ) uuid_map[uuid] = e;
  return uuid_map;
}

entt::entity CryptSystem::find_intersecting_multiblock( const Cmp::Position &pos_cmp )
{
  for ( auto [crypt_entt, crypt_cmp] : reg().view<Cmp::Crypt::BuildingMultiBlock>().each() )
  {
    if ( pos_cmp.findIntersection( crypt_cmp ) ) return crypt_entt;
  }
  return entt::null;
}

void CryptSystem::decorate_interior_wall( entt::entity main_entt, const Cmp::Position &main_pos_cmp, RoomWallType room_wall_type )
{
  const Sprites::SpriteSheet &ss_main = Sys::SpriteStore::instance().get( "sprite.crypt.wall.int.main" );
  const Sprites::SpriteSheet &ss_cap = Sys::SpriteStore::instance().get( "sprite.crypt.wall.int.cap" );
  auto uuid = Cmp::UUID::generate();
  auto reserved_sm = m_reserved_sm.lock();

  int tile_idx = static_cast<int>( room_wall_type );
  Factory::Obstacle::add_obstacle( reg(), main_entt );
  Factory::Obstacle::decorate_obstacle( reg(), main_entt, main_pos_cmp, ss_main, tile_idx, ss_main.zorder( tile_idx, main_pos_cmp.y() ) );
  reg().emplace_or_replace<Cmp::UUID>( main_entt, uuid );

  // We place the room borders on top of the regular interior wall block so to prevent z-fighting,
  // we add the json zorder to the y-axis position as the total zorder
  auto cap_entt = reg().create();
  Cmp::Position cap_position( { main_pos_cmp.x(), main_pos_cmp.y() - main_pos_cmp.size.y }, main_pos_cmp.size );
  reg().emplace_or_replace<Cmp::Position>( cap_entt, cap_position );
  // keep the cap visible over an exterior wall sprite in the row above
  const float cap_zorder = Factory::Obstacle::cap_zorder_over_walls( reg(), reserved_sm.get(), main_pos_cmp, cap_position,
                                                                     ss_cap.zorder( tile_idx, main_pos_cmp.y() ) );
  Factory::Obstacle::decorate_obstacle( reg(), cap_entt, cap_position, ss_cap, tile_idx, cap_zorder, false );
  if ( reserved_sm ) reserved_sm->insert( cap_entt, cap_position );
  reg().emplace_or_replace<Cmp::UUID>( cap_entt, uuid );
  Factory::Obstacle::add_obstacle_cap( reg(), cap_entt );
}

void CryptSystem::close_open_rooms( const Cmp::Position &player_pos_cmp )
{
  // gather all the open rooms into a list
  for ( auto [open_room_entt, open_room_cmp] : reg().view<Cmp::Crypt::RoomOpen>().each() )
  {
    if ( open_room_cmp.findIntersection( player_pos_cmp ) ) continue;

    // transfer the position list to the new open room before destroying the closed room
    Cmp::Crypt::RoomClosed new_closed_room( open_room_cmp.position, open_room_cmp.size );
    new_closed_room.m_position_list = open_room_cmp.m_position_list;
    new_closed_room.m_border_position_list = open_room_cmp.m_border_position_list;

    reg().emplace_or_replace<Cmp::Crypt::RoomClosed>( open_room_entt, std::move( new_closed_room ) );
    reg().remove<Cmp::Crypt::RoomOpen>( open_room_entt );
  }
}

void CryptSystem::fill_closed_rooms( const Factory::Obstacle::UUIDEntityMap &uuid_map )
{
  PathFinding::SpatialHashGridSharedPtr pathfinding_navmesh = m_npc_navmesh.lock();
  if ( not pathfinding_navmesh ) throw std::runtime_error( "CryptSystem::fill_closed_rooms() - unable to lock pathfinding navmesh" );
  auto reserved_sm = m_reserved_sm.lock();

  for ( auto [closed_room_entt, closed_room_cmp] : reg().view<Cmp::Crypt::RoomClosed>().each() )
  {
    for ( const auto &[pos_entt, pos_cmp] : closed_room_cmp.m_position_list )
    {
      if ( reg().all_of<Cmp::Obstacle>( pos_entt ) ) continue;
      if ( reg().any_of<Cmp::FootStepTimer, Cmp::FootStepAlpha, Cmp::Direction>( pos_entt ) ) continue;

      Factory::Obstacle::remove_obstacle( reg(), pos_entt, Factory::Obstacle::DeleteExtras::Yes, uuid_map, reserved_sm );
      decorate_interior_wall( pos_entt, pos_cmp, RoomWallType::INTERIOR );
      pathfinding_navmesh->remove( pos_entt, pos_cmp );
      if ( auto player_navmesh = m_player_navmesh.lock() ) { player_navmesh->insert( pos_entt, pos_cmp ); }
    }
  }

  for ( auto [closed_room_entt, closed_room_cmp] : reg().view<Cmp::Crypt::RoomClosed>().each() )
  {
    for ( const auto &[pos_entt, pos_cmp] : closed_room_cmp.m_border_position_list )
    {
      // skip position outside closed room area or if position already has existing obstacle
      // if ( not closed_room_cmp.findIntersection( pos_cmp ) ) continue;
      if ( reg().all_of<Cmp::Obstacle>( pos_entt ) ) continue;
      if ( reg().any_of<Cmp::FootStepTimer, Cmp::FootStepAlpha, Cmp::Direction>( pos_entt ) ) continue;

      Factory::Obstacle::remove_obstacle( reg(), pos_entt, Factory::Obstacle::DeleteExtras::Yes, uuid_map, reserved_sm );
      decorate_interior_wall( pos_entt, pos_cmp, RoomWallType::BORDER );
      pathfinding_navmesh->remove( pos_entt, pos_cmp );
      if ( auto player_navmesh = m_player_navmesh.lock() ) { player_navmesh->insert( pos_entt, pos_cmp ); }
    }
  }
}

void CryptSystem::open_selected_rooms( const std::set<entt::entity> &selected_rooms )
{
  for ( auto [closed_room_entt, closed_room_cmp] : reg().view<Cmp::Crypt::RoomClosed>().each() )
  {
    if ( selected_rooms.find( closed_room_entt ) == selected_rooms.end() ) continue;

    // transfer the position list to the new open room before destroying the closed room
    Cmp::Crypt::RoomOpen new_open_room( closed_room_cmp.position, closed_room_cmp.size );
    new_open_room.m_position_list = closed_room_cmp.m_position_list;
    new_open_room.m_border_position_list = closed_room_cmp.m_border_position_list;

    reg().emplace_or_replace<Cmp::Crypt::RoomOpen>( closed_room_entt, std::move( new_open_room ) );
    reg().remove<Cmp::Crypt::RoomClosed>( closed_room_entt );
  }
}

void CryptSystem::open_all_rooms()
{
  std::set<entt::entity> all_rooms;
  for ( auto [closed_room_entt, closed_room_cmp] : reg().view<Cmp::Crypt::RoomClosed>().each() )
  {
    all_rooms.insert( closed_room_entt );
  }
  open_selected_rooms( all_rooms );
}

void CryptSystem::empty_open_rooms( const Factory::Obstacle::UUIDEntityMap &uuid_map )
{
  auto reserved_sm = m_reserved_sm.lock();

  for ( auto [open_room_entt, open_room_cmp] : reg().view<Cmp::Crypt::RoomOpen>().each() )
  {
    for ( const auto &[pos_entt, pos_cmp] : open_room_cmp.m_position_list )
    {
      // skip position outside open room area or if position doesn't have existing obstacle
      if ( not open_room_cmp.findIntersection( pos_cmp ) ) continue;
      if ( not reg().all_of<Cmp::Obstacle>( pos_entt ) ) continue;

      Factory::Obstacle::remove_obstacle( reg(), pos_entt, Factory::Obstacle::DeleteExtras::Yes, uuid_map, reserved_sm );
      if ( PathFinding::SpatialHashGridSharedPtr pathfinding_navmesh = m_npc_navmesh.lock() ) { pathfinding_navmesh->insert( pos_entt, pos_cmp ); }
      if ( auto player_navmesh = m_player_navmesh.lock() ) { player_navmesh->remove( pos_entt, pos_cmp ); }
    }

    for ( const auto &[pos_entt, pos_cmp] : open_room_cmp.m_border_position_list )
    {
      if ( not reg().all_of<Cmp::Obstacle>( pos_entt ) ) continue;
      Factory::Obstacle::remove_obstacle( reg(), pos_entt, Factory::Obstacle::DeleteExtras::Yes, uuid_map, reserved_sm );
      decorate_interior_wall( pos_entt, pos_cmp, RoomWallType::BORDER );
    }
  }
}

void CryptSystem::add_lava_pit_open_rooms( const Cmp::Position &player_pos_cmp )
{
  PathFinding::SpatialHashGridSharedPtr pathfinding_navmesh = m_npc_navmesh.lock();
  if ( not pathfinding_navmesh ) { throw std::runtime_error( "CryptSystem::add_lava_pit_open_rooms - Could not access SpatialHashGridSharedPtr" ); }
  auto open_room_view = reg().view<Cmp::Crypt::RoomOpen>();
  for ( auto [open_room_entt, open_room_cmp] : open_room_view.each() )
  {
    if ( open_room_cmp.findIntersection( player_pos_cmp ) ) continue; // skip occupied rooms
    Factory::Crypt::create_crypt_lava_pit( reg(), open_room_cmp, pathfinding_navmesh );
  }
}

void CryptSystem::do_lava_pit_animation( sf::Time dt )
{
  const auto fireball_tag = std::string( Cmp::Particle::LavaFireballParticleSprite::kLavaPitTag );

  // remove any landed (completed) lava fireballs
  Factory::Particle::delete_expired_particle_sprites( reg(), fireball_tag );

  m_lava_effect_cooldown_elapsed += dt;
  if ( m_lava_effect_cooldown_elapsed < m_lava_effect_cooldown_threshold ) return;
  m_lava_effect_cooldown_elapsed = sf::Time::Zero;

  // add N new lava fireballs
  auto found_lava_cell_entts = Utils::Rnd::get_n_rand_components<Cmp::Crypt::RoomLavaPitCell>( reg(), 1, {}, {} );

  for ( auto lava_cell_entt : found_lava_cell_entts )
  {
    // disabled CryptRoomLavaPitCells have no zorder
    auto *lava_zorder_cmp = reg().try_get<Cmp::ZOrderValue>( lava_cell_entt );
    if ( not lava_zorder_cmp ) continue;

    auto *lava_cell_cmp = reg().try_get<Cmp::Crypt::RoomLavaPitCell>( lava_cell_entt );
    if ( not lava_cell_cmp ) continue;

    auto fireball_uuid = Cmp::UUID::generate();
    Factory::Particle::add_lava_fireball_ps( reg(), fireball_tag, 1, 2.f, 125.f, 3.f, fireball_uuid, lava_cell_cmp->getCenter(),
                                             lava_cell_cmp->position.y + 64.f );
  }
}

void CryptSystem::remove_lava_pit_open_rooms( const Cmp::Position &player_pos_cmp )
{
  auto lava_pit_view = reg().view<Cmp::Crypt::RoomLavaPit>();
  for ( auto [open_room_entt, open_room_cmp] : reg().view<Cmp::Crypt::RoomOpen>().each() )
  {
    if ( open_room_cmp.findIntersection( player_pos_cmp ) ) continue; // skip occupied rooms
    for ( auto [lava_pit_entt, lava_pit_cmp] : lava_pit_view.each() )
    {
      if ( not open_room_cmp.findIntersection( lava_pit_cmp ) ) continue;
      if ( PathFinding::SpatialHashGridSharedPtr pathfinding_navmesh = m_npc_navmesh.lock() )
      {
        Factory::Crypt::destroy_crypt_lava_pit( reg(), lava_pit_entt, pathfinding_navmesh );
      }
    }
  }
}

void CryptSystem::check_lava_pit_collision()
{
  if ( Utils::Player::get_mortality( reg() ).state == Cmp::Player::Mortality::State::DEAD ) return;
  // balancing over the lava's edge: PlayerSystem::update_hazard_balance() decides whether they fall into that cell
  const auto *balance_cmp = reg().try_get<Cmp::Player::HazardBalance>( Utils::Player::get_entity( reg() ) );

  // centre probe, matching PlayerSystem's balance window (Cmp::Player::HazardBalance) which holds the player half over the edge
  const auto player_hitbox = Utils::Collision::lethal_hazard_probe( reg(), Utils::Player::get_position( reg() ) );
  for ( auto [lava_cell_entt, lava_cell_cmp] : reg().view<Cmp::Crypt::RoomLavaPitCell>().each() )
  {
    if ( balance_cmp and balance_cmp->hazard == lava_cell_entt ) continue;
    if ( not player_hitbox.findIntersection( lava_cell_cmp ) ) continue;
    Utils::Crypt::reset_crypt_shuffle_timer( reg() );

    get_systems_event_queue().enqueue( Events::PlayerMortalityEvent( Cmp::Player::Mortality::State::IGNITED, lava_cell_cmp ) );
  }
}

void CryptSystem::check_lava_pit_activation_by_proximity()
{
  auto player_pos_cmp = Utils::Player::get_position( reg() );
  auto player_hitbox_enable = Cmp::RectBounds::scaled( player_pos_cmp.position, player_pos_cmp.size, 2.f );
  auto player_hitbox_disable = Cmp::RectBounds::scaled( player_pos_cmp.position, player_pos_cmp.size, 5.f );
  int num_lava_pits_intersect = 0;
  for ( auto [lava_pit_entt, lava_pit_cmp] : reg().view<Cmp::Crypt::RoomLavaPit>().each() )
  {
    if ( player_hitbox_enable.findIntersection( lava_pit_cmp ) ) num_lava_pits_intersect++;
    for ( auto [lava_cell_entt, lava_cell_cmp] : reg().view<Cmp::Crypt::RoomLavaPitCell>().each() )
    {

      if ( not lava_cell_cmp.findIntersection( lava_pit_cmp ) ) continue;
      if ( player_hitbox_enable.findIntersection( lava_pit_cmp ) )
      {
        // enable rendering of this cell by adding a zorder component
        reg().emplace_or_replace<Cmp::ZOrderValue>( lava_cell_entt, lava_cell_cmp.position.y );
      }
      else if ( not player_hitbox_disable.findIntersection( lava_pit_cmp ) )
      {
        // disable the rendering of this cell by removing its zorder component
        reg().remove<Cmp::ZOrderValue>( lava_cell_entt );
      }
    }
  }

  // finally play/stop sound if any/all lava pits activated/deactivated
  if ( num_lava_pits_intersect > 0 )
  {
    auto sfx_status = m_sound_bank.get_effect( "bubbling_lava" ).getStatus();
    if ( sfx_status != sf::Sound::Status::Playing ) m_sound_bank.get_effect( "bubbling_lava" ).play();
  }
  else
  {
    //
    m_sound_bank.get_effect( "bubbling_lava" ).stop();
  }
}

void CryptSystem::check_spike_trap_collision( bool include_player )
{
  const bool player_alive = Utils::Player::get_mortality( reg() ).state != Cmp::Player::Mortality::State::DEAD;
  const bool check_player = include_player and player_alive;
  Cmp::Position player_pos = Utils::Player::get_position( reg() );
  auto player_hitbox = Cmp::RectBounds::scaled( player_pos.position, player_pos.size, 0.5f );

  // gathered first: killing an NPC destroys its entity
  std::vector<entt::entity> skewered_npcs;
  for ( auto [spike_trap_entt, spike_trap_cmp, spike_trap_anim_cmp] : reg().view<Cmp::Crypt::PassageSpikeTrap, Cmp::AnimData>().each() )
  {
    // a triggered trap only kills once its spikes are seen to be out
    if ( not spike_trap_anim_cmp.m_enabled or not Cmp::Crypt::PassageSpikeTrap::is_extended( spike_trap_anim_cmp.m_current_frame ) ) continue;
    Cmp::Position spike_trap_hitbox( spike_trap_cmp, Constants::kGridSizePxF );

    if ( check_player and player_hitbox.findIntersection( spike_trap_hitbox ) )
    {
      Utils::Crypt::reset_crypt_shuffle_timer( reg() );
      get_systems_event_queue().enqueue( Events::PlayerMortalityEvent( Cmp::Player::Mortality::State::SKEWERED, spike_trap_hitbox ) );
    }

    // the extended spikes skewer any NPC on them too, with the same centred half-size hitbox as the player
    for ( auto [npc_entt, npc_cmp, npc_pos_cmp] : reg().view<Cmp::Npc::NPC, Cmp::Position>().each() )
    {
      if ( not Cmp::RectBounds::scaled( npc_pos_cmp.position, npc_pos_cmp.size, 0.5f ).findIntersection( spike_trap_hitbox ) ) continue;
      if ( std::ranges::find( skewered_npcs, npc_entt ) == skewered_npcs.end() ) skewered_npcs.push_back( npc_entt );
    }
  }

  for ( entt::entity npc_entt : skewered_npcs )
  {
    SPDLOG_DEBUG( "NPC entity {} skewered by a spike trap", static_cast<int>( npc_entt ) );
    // the same splat as a skewered player (see PlayerSystem's SKEWERED death)
    get_systems_event_queue().trigger( Events::DestroyNpcEvent( npc_entt, Sys::SpriteKey( "sprite.death.anim.bloodsplat" ), "player_blood_splat" ) );
  }
}

void CryptSystem::check_spike_trap_activation_by_proximity( sf::Time dt )
{
  auto player_pos_cmp = Utils::Player::get_position( reg() );
  auto player_hitbox_enable = Cmp::RectBounds::scaled( player_pos_cmp.position, player_pos_cmp.size, 2.f );
  auto player_hitbox_disable = Cmp::RectBounds::scaled( player_pos_cmp.position, player_pos_cmp.size, 5.f );
  for ( auto [spike_trap_entt, spike_trap_cmp, spike_trap_anim_cmp] : reg().view<Cmp::Crypt::PassageSpikeTrap, Cmp::AnimData>().each() )
  {
    spike_trap_cmp.m_cooldown_timer += dt;
    auto spike_trap_hitbox = sf::FloatRect( spike_trap_cmp, Constants::kGridSizePxF );
    if ( player_hitbox_enable.findIntersection( spike_trap_hitbox ) )
    {
      if ( spike_trap_cmp.m_cooldown_timer > spike_trap_cmp.m_cooldown_threshold )
      {
        spike_trap_anim_cmp.m_enabled = true;
        spike_trap_cmp.m_cooldown_timer = sf::Time::Zero;

        auto sfx_status = m_sound_bank.get_effect( "spike_trap" ).getStatus();
        if ( sfx_status != sf::Sound::Status::Playing ) { m_sound_bank.get_effect( "spike_trap" ).play(); }
      }
    }
    else if ( not player_hitbox_disable.findIntersection( spike_trap_hitbox ) )
    {
      spike_trap_anim_cmp.m_enabled = false;
      spike_trap_anim_cmp.m_current_frame = spike_trap_anim_cmp.m_base_frame;
      spike_trap_cmp.m_cooldown_timer = spike_trap_cmp.m_cooldown_threshold;
    }
  }
}

std::vector<entt::entity> CryptSystem::get_available_room_positions()
{
  std::vector<entt::entity> internal_room_entts;

  for ( auto [open_room_entt, open_room_cmp] : reg().view<Cmp::Crypt::RoomOpen>().each() )
  {
    if ( Utils::Player::get_position( reg() ).findIntersection( open_room_cmp ) ) continue;

    // use pre-built position list instead of iterating all positions
    for ( auto &[pos_entt, pos_cmp] : open_room_cmp.m_position_list )
    {
      if ( not reg().valid( pos_entt ) ) continue;

      bool intersects_lava = false;
      for ( auto [lava_pit_entt, lava_pit_cmp] : reg().view<Cmp::Crypt::RoomLavaPit>().each() )
      {
        if ( pos_cmp.findIntersection( lava_pit_cmp ) )
        {
          intersects_lava = true;
          break;
        }
      }
      if ( intersects_lava ) continue;

      bool intersects_lever = false;
      for ( auto [lever_entt, lever_cmp, lever_pos_cmp] : reg().view<Cmp::Crypt::Lever, Cmp::Position>().each() )
      {
        if ( pos_cmp.findIntersection( lever_pos_cmp ) )
        {
          intersects_lever = true;
          break;
        }
      }
      if ( intersects_lever ) continue;

      bool intersects_chest = false;
      for ( auto [chest_entt, chest_cmp, chest_pos_cmp] : reg().view<Cmp::Crypt::Chest, Cmp::Position>().each() )
      {
        if ( pos_cmp.findIntersection( chest_pos_cmp ) )
        {
          intersects_chest = true;
          break;
        }
      }
      if ( intersects_chest ) continue;

      bool intersects_passageblock = false;
      for ( auto [pblock_entt, pblock_cmp] : reg().view<Cmp::Crypt::PassageBlock>().each() )
      {
        auto expanded_hitbox = Cmp::RectBounds::scaled( pos_cmp.position, pos_cmp.size, 4.f );
        if ( expanded_hitbox.findIntersection( sf::FloatRect( pblock_cmp, Constants::kGridSizePxF ) ) )
        {
          intersects_passageblock = true;
          break;
        }
      }
      if ( intersects_passageblock ) continue;

      internal_room_entts.push_back( pos_entt );
    }
  }

  return internal_room_entts;
}

void CryptSystem::add_chest_to_open_rooms( const Cmp::Position &player_pos_cmp )
{
  auto is_invalid_position = [&]( const Cmp::Crypt::RoomOpen &open_room_cmp, entt::entity selected_entt, const sf::Vector2f &selected_pos ) -> bool
  {
    auto open_room_width = open_room_cmp.position.x + open_room_cmp.size.x;

    // only an intact wall: a border tile without its obstacle is a passage opening, which a chest would block
    if ( not reg().all_of<Cmp::Obstacle>( selected_entt ) ) return true;
    // skip bottom edge and all corner border positons
    if ( selected_pos.y >= open_room_cmp.position.y + ( open_room_cmp.size.y - Constants::kGridSizePxF.y ) ) return true;
    if ( selected_pos.x >= open_room_width and selected_pos.y <= open_room_cmp.position.y ) return true;
    if ( selected_pos.x <= open_room_cmp.position.x and selected_pos.y <= open_room_cmp.position.y ) return true;
    return false;
  };

  for ( auto [open_room_entt, open_room_cmp] : reg().view<Cmp::Crypt::RoomOpen>().each() )
  {
    if ( open_room_cmp.findIntersection( player_pos_cmp ) ) continue;
    Cmp::RandomInt room_border_picker( 0, static_cast<int>( open_room_cmp.m_border_position_list.size() ) - 1 );

    size_t iterations = 0;
    bool invalid_pos_found = true;
    while ( invalid_pos_found and iterations < open_room_cmp.m_border_position_list.size() )
    {
      auto [selected_entt, selected_pos] = open_room_cmp.m_border_position_list[room_border_picker.gen()];

      invalid_pos_found = is_invalid_position( open_room_cmp, selected_entt, selected_pos.position );
      iterations++;
      if ( invalid_pos_found ) { continue; }

      float zorder = Sys::SpriteStore::instance().get( "sprite.crypt.chest" ).zorder( 0, selected_pos.y() );

      Factory::Obstacle::remove_obstacle( reg(), selected_entt, Factory::Obstacle::DeleteExtras::Yes, m_reserved_sm.lock() );
      auto chest_entt = Factory::Crypt::create_crypt_chest( reg(), selected_pos.position, "sprite.crypt.chest", 0, zorder );
      if ( auto player_navmesh = m_player_navmesh.lock() ) { player_navmesh->insert( chest_entt, selected_pos ); }
      SPDLOG_DEBUG( "Added chest to position: {},{}", selected_pos.position.x, selected_pos.position.y );
    }
  }
}

void CryptSystem::add_lever_to_open_rooms()
{
  auto internal_room_entts = get_available_room_positions();
  Sys::SpriteKey lever_sprite_type = "sprite.crypt.switch";
  unsigned int disabled_lever_sprite_idx = 0;
  float zorder = Sys::SpriteStore::instance().get( lever_sprite_type ).sprite_size().y;

  // add one lever to one room picked from the pool of candidates room positions
  Cmp::RandomInt room_position_picker( 0, static_cast<int>( internal_room_entts.size() ) - 1 );
  auto selected_entt = internal_room_entts[room_position_picker.gen()];
  auto *room_pos = reg().try_get<Cmp::Position>( selected_entt );
  if ( not room_pos )
  {
    SPDLOG_WARN( "Selected room entity has no Cmp::Position - cannot place lever" );
    return;
  }
  Factory::Crypt::create_crypt_lever( reg(), room_pos->position, lever_sprite_type, disabled_lever_sprite_idx, zorder );
  SPDLOG_DEBUG( "Added lever to position: {},{}", room_pos->position.x, room_pos->position.y );
}

void CryptSystem::remove_lever_open_rooms( const Cmp::Position &player_pos_cmp )
{
  for ( auto [lever_entt, lever_cmp, lever_pos_cmp] : reg().view<Cmp::Crypt::Lever, Cmp::Position>().each() )
  {
    for ( auto [open_room_entt, open_room_cmp] : reg().view<Cmp::Crypt::RoomOpen>().each() )
    {
      if ( not open_room_cmp.findIntersection( lever_pos_cmp ) ) continue;
      if ( open_room_cmp.findIntersection( player_pos_cmp ) ) continue;

      Factory::Crypt::destroy_crypt_lever( reg(), lever_entt );
    }
  }
}

void CryptSystem::remove_chest_open_rooms( const Cmp::Position &player_pos_cmp )
{

  for ( auto [chest_entt, chest_cmp, chest_pos_cmp] : reg().view<Cmp::Crypt::Chest, Cmp::Position>().each() )
  {
    bool player_in_same_room = false;
    for ( auto [open_room_entt, open_room_cmp] : reg().view<Cmp::Crypt::RoomOpen>().each() )
    {
      if ( not open_room_cmp.findIntersection( player_pos_cmp ) ) continue; // player not in this room

      // expand room bounds by 1 tile to include border positions where chests are placed
      // sf::FloatRect expanded_room(
      //     sf::Vector2f{ open_room_cmp.position.x - Constants::kGridSizePxF.x, open_room_cmp.position.y - Constants::kGridSizePxF.y },
      //     sf::Vector2f{ open_room_cmp.size.x + Constants::kGridSizePxF.x * 2.f, open_room_cmp.size.y + Constants::kGridSizePxF.y * 2.f } );

      auto expanded_room = Cmp::RectBounds::expanded( open_room_cmp, 1 );

      if ( expanded_room.findIntersection( chest_pos_cmp ) )
      {
        player_in_same_room = true;
        break;
      }
    }

    if ( not player_in_same_room ) { Factory::Crypt::destroy_crypt_chest( reg(), chest_entt ); }
  }
}

void CryptSystem::remove_all_levers()
{
  for ( auto [lever_entt, lever_cmp, lever_pos_cmp] : reg().view<Cmp::Crypt::Lever, Cmp::Position>().each() )

  {
    Factory::Crypt::destroy_crypt_lever( reg(), lever_entt );
  }
}

void CryptSystem::remove_all_chests()
{
  for ( auto [chest_entt, chest_cmp, chest_pos_cmp] : reg().view<Cmp::Crypt::Chest, Cmp::Position>().each() )
  {
    Factory::Crypt::destroy_crypt_chest( reg(), chest_entt );
    if ( auto player_navmesh = m_player_navmesh.lock() ) { player_navmesh->remove( chest_entt, chest_pos_cmp ); }
  }
}

void CryptSystem::spawn_npc_in_open_rooms( std::span<const Sys::NpcKey> npc_types, int count )
{
  if ( npc_types.empty() or count <= 0 ) return;

  auto open_room_view = reg().view<Cmp::Crypt::RoomOpen>();
  std::vector<Cmp::Crypt::RoomOpen> open_room_list;

  // Collect all open rooms
  for ( auto [open_room_entt, open_room_cmp] : open_room_view.each() )
  {
    open_room_list.push_back( open_room_cmp );
  }

  // Early return if not enough rooms
  if ( open_room_list.size() < 2 )
  {
    SPDLOG_WARN( "Not enough open rooms to spawn 2 NPCs. Available rooms: {}", open_room_list.size() );
    return;
  }

  // Spawn the requested number of NPCs or the max number of rooms: whichever is smallest.
  const int npcs_to_spawn = std::min( count, static_cast<int>( open_room_list.size() ) );
  Cmp::RandomInt npc_type_picker( 0, static_cast<int>( npc_types.size() ) - 1 );

  for ( int r = 0; r < npcs_to_spawn; r++ )
  {
    // Select a random room from remaining rooms
    Cmp::RandomInt room_picker( 0, static_cast<int>( open_room_list.size() ) - 1 );
    std::size_t selected_idx = room_picker.gen();

    // Extract the selected room
    auto extracted_open_room_cmp = std::move( open_room_list[selected_idx] );

    if ( selected_idx < open_room_list.size() - 1 )
    {
      // Remove selected room using swap and pop to maintain efficiency
      open_room_list[selected_idx] = std::move( open_room_list.back() );
    }
    open_room_list.pop_back();

    // Spawn NPC in the selected room
    auto spawn_position = Utils::snap_to_grid( extracted_open_room_cmp.getCenter() );
    const auto &npc_type = npc_types[static_cast<std::size_t>( npc_type_picker.gen() )];
    get_systems_event_queue().trigger( Events::CreateNpcEvent( npc_type, Cmp::Position( spawn_position, Constants::kGridSizePxF ) ) );

    SPDLOG_DEBUG( "Spawned NPC {} ({}) at position ({}, {})", r + 1, npc_type, spawn_position.x, spawn_position.y );
  }
}

void CryptSystem::spawn_npc_per_open_room( const Sys::NpcKey &npc_type, int per_room )
{
  if ( per_room <= 0 ) return;
  auto npc_navmesh = m_npc_navmesh.lock();
  if ( not npc_navmesh )
  {
    SPDLOG_WARN( "No NPC navmesh: cannot spawn {} in open rooms", npc_type );
    return;
  }

  Cmp::RandomInt rng( 0, 1 );
  for ( auto [open_room_entt, open_room_cmp] : reg().view<Cmp::Crypt::RoomOpen>().each() )
  {
    std::vector<Cmp::Position> candidates;
    for ( const auto &[pos_entt, pos_cmp] : open_room_cmp.m_position_list )
    {
      if ( not reg().valid( pos_entt ) ) continue;
      if ( not PathFinding::is_walkable( reg(), *npc_navmesh, pos_cmp ) ) continue;
      candidates.push_back( pos_cmp );
    }
    std::shuffle( candidates.begin(), candidates.end(), rng );

    int spawned = 0;
    for ( const auto &candidate : candidates )
    {
      if ( spawned >= per_room ) break;
      // the cells taken by NPCs spawned so far, in this room or earlier ones
      if ( Utils::Collision::any_intersects<Cmp::Npc::NPC>( reg(), Cmp::RectBounds::scaled( candidate, 0.5f ) ) ) continue;
      get_systems_event_queue().trigger( Events::CreateNpcEvent( npc_type, Cmp::Position( candidate.position, Constants::kGridSizePxF ) ) );
      ++spawned;
    }
    if ( spawned < per_room ) { SPDLOG_WARN( "Spawned {}/{} {} in an open room: not enough free cells", spawned, per_room, npc_type ); }
  }
}

void CryptSystem::check_cobweb_slowdown()
{
  const float cobweb_factor = Sys::PersistSystem::get<Cmp::Persist::CobwebSlowFactor>( reg() ).get_value();
  Utils::Player::set_speed_penalty( reg(), Utils::Player::is_on_cobweb( reg() ) ? cobweb_factor : 0.0f,
                                    m_sound_bank.get_effect( "cobweb_movement" ) );
}

void CryptSystem::add_rotten_walls( int per_room )
{
  if ( per_room <= 0 ) return;
  auto npc_navmesh = m_npc_navmesh.lock();
  if ( not npc_navmesh )
  {
    SPDLOG_WARN( "No NPC navmesh: cannot place rotten walls" );
    return;
  }

  const Sprites::SpriteSheet &ss_main = Sys::SpriteStore::instance().get( "sprite.crypt.wall.int.main" );
  const Sprites::SpriteSheet &ss_cap = Sys::SpriteStore::instance().get( "sprite.crypt.wall.int.cap" );

  Cmp::RandomInt rng( 0, 1 );
  int placed_total = 0;
  for ( auto [open_room_entt, open_room_cmp] : reg().view<Cmp::Crypt::RoomOpen>().each() )
  {
    // border walls still standing (passages break through some), with walkable floor of this room beside them
    std::vector<entt::entity> candidates;
    for ( const auto &[wall_entt, wall_pos_cmp] : open_room_cmp.m_border_position_list )
    {
      if ( not reg().valid( wall_entt ) or not reg().all_of<Cmp::Obstacle, Cmp::UUID>( wall_entt ) ) continue;
      if ( reg().all_of<Cmp::Crypt::RottenWall>( wall_entt ) ) continue;
      const auto *anim_cmp = reg().try_get<Cmp::AnimData>( wall_entt );
      if ( not anim_cmp or anim_cmp->m_sprite_type != ss_main.type() ) continue;

      bool beside_floor = false;
      for ( auto c : Utils::Cardinal() )
      {
        const Cmp::Position next( wall_pos_cmp.position + c.vector().componentWiseMul( Constants::kGridSizePxF ), wall_pos_cmp.size );
        if ( open_room_cmp.contains( next.getCenter() ) and PathFinding::is_walkable( reg(), *npc_navmesh, next ) )
        {
          beside_floor = true;
          break;
        }
      }
      if ( beside_floor ) candidates.push_back( wall_entt );
    }
    std::shuffle( candidates.begin(), candidates.end(), rng );
    if ( candidates.size() > static_cast<std::size_t>( per_room ) ) candidates.resize( static_cast<std::size_t>( per_room ) );

    for ( entt::entity wall_entt : candidates )
    {
      const auto &wall_pos_cmp = reg().get<Cmp::Position>( wall_entt );
      const auto &wall_uuid_cmp = reg().get<Cmp::UUID>( wall_entt );
      // re-skin in place, keeping the z-order the wall was given when it was built
      Factory::Obstacle::decorate_obstacle( reg(), wall_entt, wall_pos_cmp, ss_main, kRottenWallSpriteIdx,
                                            reg().get<Cmp::ZOrderValue>( wall_entt ).get() );
      for ( auto [cap_entt, cap_cmp, cap_uuid_cmp, cap_pos_cmp, cap_zorder_cmp] :
            reg().view<Cmp::ObstacleCap, Cmp::UUID, Cmp::Position, Cmp::ZOrderValue>().each() )
      {
        if ( cap_uuid_cmp != wall_uuid_cmp ) continue;
        Factory::Obstacle::decorate_obstacle( reg(), cap_entt, cap_pos_cmp, ss_cap, kRottenWallSpriteIdx, cap_zorder_cmp.get(), false );
      }
      reg().emplace_or_replace<Cmp::Crypt::RottenWall>( wall_entt );
      ++placed_total;
    }
  }
  SPDLOG_INFO( "Placed {} rotten walls", placed_total );
}

void CryptSystem::add_whirlpools( std::size_t max_count )
{
  if ( max_count == 0 ) return;
  auto npc_navmesh = m_npc_navmesh.lock();
  if ( not npc_navmesh )
  {
    SPDLOG_WARN( "No NPC navmesh: cannot place whirlpools" );
    return;
  }
  auto reserved_sm = m_reserved_sm.lock();
  auto item_sm = m_item_sm.lock();
  auto loot_sm = m_loot_sm.lock();

  // a circle (centre, radius) touches a rect if the rect's nearest point to the centre is within the radius
  const auto circle_touches = []( sf::Vector2f centre, float radius, const sf::FloatRect &rect )
  {
    const sf::Vector2f nearest{ std::clamp( centre.x, rect.position.x, rect.position.x + rect.size.x ),
                                std::clamp( centre.y, rect.position.y, rect.position.y + rect.size.y ) };
    return ( centre - nearest ).lengthSquared() < radius * radius;
  };

  // whirlpools never cover a chest or a spike trap
  std::vector<sf::FloatRect> no_go;
  for ( auto [chest_entt, chest_cmp, chest_pos_cmp] : reg().view<Cmp::Crypt::Chest, Cmp::Position>().each() )
  {
    no_go.push_back( chest_pos_cmp );
  }
  for ( auto [spike_entt, spike_cmp, spike_pos_cmp] : reg().view<Cmp::Crypt::PassageSpikeTrap, Cmp::Position>().each() )
  {
    no_go.push_back( spike_pos_cmp );
  }

  // the player must never arrive inside a whirlpool's pull, and the objective stays calm
  const sf::FloatRect start_room = get_crypt_room_start().second;
  const sf::FloatRect end_room = get_crypt_room_end().second;
  const sf::FloatRect player_start( Utils::scene_setting<Cmp::SceneSettings::PlayerStartPosition>( reg() ).position, Constants::kGridSizePxF );

  // a single cell a whirlpool may cover
  std::set<std::pair<int, int>> open_cells;
  for ( auto [tile_entt, tile_pos_cmp] : reg().view<Cmp::WorldTile, Cmp::Position>( entt::exclude<Cmp::Obstacle> ).each() )
  {
    if ( not PathFinding::is_walkable( reg(), *npc_navmesh, tile_pos_cmp ) ) continue;
    if ( reserved_sm and not reserved_sm->at( tile_pos_cmp ).empty() ) continue;
    if ( item_sm and not item_sm->at( tile_pos_cmp ).empty() ) continue;
    if ( loot_sm and not loot_sm->at( tile_pos_cmp ).empty() ) continue;
    if ( std::ranges::any_of( no_go, [&]( const sf::FloatRect &rect ) { return rect.findIntersection( tile_pos_cmp ).has_value(); } ) ) continue;
    const sf::Vector2i cell = Utils::Grid::px_to_cell( tile_pos_cmp.getCenter() );
    open_cells.emplace( cell.x, cell.y );
  }

  struct Candidate
  {
    sf::Vector2f top_left;
    sf::Vector2f centre;
    float size_px;
    // the larger of the pull and the footprint, so whirlpools keep apart even with the pull disabled
    float reach_px;
  };

  // every top-left cell whose whole footprint of `cells` x `cells` is open, its reach clear of the protected areas
  const auto gather = [&]( int cells )
  {
    std::vector<Candidate> candidates;
    const float size_px = static_cast<float>( cells ) * Constants::kGridSizePxF.x;
    const float reach_px = std::max( AttractorWellQuery<Cmp::Crypt::Whirlpool>::well_radius( reg(), Cmp::Crypt::Whirlpool{ size_px } ), size_px * 0.5f );
    for ( const auto &[cx, cy] : open_cells )
    {
      bool fits = true;
      for ( int dy = 0; dy < cells and fits; ++dy )
      {
        for ( int dx = 0; dx < cells and fits; ++dx )
        {
          fits = open_cells.contains( { cx + dx, cy + dy } );
        }
      }
      if ( not fits ) continue;
      const sf::Vector2f top_left{ static_cast<float>( cx ) * Constants::kGridSizePxF.x, static_cast<float>( cy ) * Constants::kGridSizePxF.y };
      const sf::Vector2f centre = top_left + sf::Vector2f{ size_px, size_px } * 0.5f;
      if ( circle_touches( centre, reach_px, start_room ) or circle_touches( centre, reach_px, end_room ) or
           circle_touches( centre, reach_px, player_start ) )
      {
        continue;
      }
      candidates.push_back( { top_left, centre, size_px, reach_px } );
    }
    return candidates;
  };
  const std::array<std::vector<Candidate>, 2> candidates_by_size{ gather( 1 ), gather( 2 ) };

  std::vector<Candidate> placed;
  // a candidate is still free while its reach overlaps no placed whirlpool's reach
  const auto is_free = [&]( const Candidate &c )
  {
    return std::ranges::none_of( placed, [&]( const Candidate &p )
    {
      const float min_dist = c.reach_px + p.reach_px;
      return ( c.centre - p.centre ).lengthSquared() < min_dist * min_dist;
    } );
  };

  Cmp::RandomInt size_roll( 0, 1 );
  while ( placed.size() < max_count )
  {
    // a random size, falling back to the other if none of that size fits any more
    const std::size_t first_size = static_cast<std::size_t>( size_roll.gen() );
    std::vector<const Candidate *> free_candidates;
    for ( std::size_t attempt = 0; attempt < 2 and free_candidates.empty(); ++attempt )
    {
      for ( const auto &c : candidates_by_size[( first_size + attempt ) % 2] )
      {
        if ( is_free( c ) ) free_candidates.push_back( &c );
      }
    }
    if ( free_candidates.empty() ) break;

    // the first goes anywhere; each later one as far as possible from those already placed
    const Candidate *pick = nullptr;
    if ( placed.empty() ) { pick = free_candidates[static_cast<std::size_t>( Cmp::RandomInt( 0, static_cast<int>( free_candidates.size() ) - 1 ).gen() )]; }
    else
    {
      float best = -1.f;
      for ( const Candidate *c : free_candidates )
      {
        float nearest = std::numeric_limits<float>::max();
        for ( const auto &p : placed )
        {
          nearest = std::min( nearest, ( c->centre - p.centre ).lengthSquared() );
        }
        if ( nearest > best )
        {
          best = nearest;
          pick = c;
        }
      }
    }
    placed.push_back( *pick );
  }

  for ( const auto &p : placed )
  {
    const sf::FloatRect footprint( p.top_left, { p.size_px, p.size_px } );
    if ( std::ranges::any_of( no_go, [&]( const sf::FloatRect &rect ) { return rect.findIntersection( footprint ).has_value(); } ) )
    {
      SPDLOG_ERROR( "Whirlpool at ({}, {}) covers a chest or spike trap", p.top_left.x, p.top_left.y );
      continue;
    }
    auto whirlpool_entt = reg().create();
    reg().emplace<Cmp::Position>( whirlpool_entt, p.top_left, sf::Vector2f{ p.size_px, p.size_px } );
    reg().emplace<Cmp::Crypt::Whirlpool>( whirlpool_entt, p.size_px );
    SPDLOG_DEBUG( "Whirlpool {}px at ({}, {})", p.size_px, p.top_left.x, p.top_left.y );
  }
  SPDLOG_INFO( "Placed {} of up to {} whirlpools", placed.size(), max_count );
}

void CryptSystem::crumble_nearby_rotten_walls( std::span<const Sys::NpcKey> spawns )
{
  // gather first: crumbling changes the views
  std::vector<entt::entity> crumbling;
  for ( auto [wall_entt, wall_pos_cmp] : reg().view<Cmp::Crypt::RottenWall, Cmp::Position>().each() )
  {
    if ( Utils::Player::is_player_near( reg(), wall_pos_cmp, kRottenWallTriggerScale ) ) crumbling.push_back( wall_entt );
  }
  if ( crumbling.empty() ) return;

  auto reserved_sm = m_reserved_sm.lock();
  for ( entt::entity wall_entt : crumbling )
  {
    Cmp::Position wall_pos_cmp = reg().get<Cmp::Position>( wall_entt );
    reg().remove<Cmp::Crypt::RottenWall>( wall_entt );

    m_sound_bank.get_effect( "pickaxe_final" ).play();
    auto dig_particle_uuid = Cmp::UUID::generate();
    Factory::Particle::add_obstacledig_ps( reg(), "crypt.obstacle.particle.dig", 50, 2.f, 50.f, 14.f, dig_particle_uuid, wall_pos_cmp.position,
                                           wall_pos_cmp.y() );

    // the wall and its cap go, leaving rubble as if it had been dug out
    Factory::Obstacle::remove_obstacle( reg(), wall_entt, Factory::Obstacle::DeleteExtras::Yes, reserved_sm );
    Factory::Bomb::add_detonated( reg(), wall_entt, wall_pos_cmp );
    if ( auto npc_navmesh = m_npc_navmesh.lock() ) { npc_navmesh->insert( wall_entt, wall_pos_cmp ); }
    if ( auto player_navmesh = m_player_navmesh.lock() ) { player_navmesh->remove( wall_entt, wall_pos_cmp ); }

    if ( spawns.empty() ) continue;
    const auto &npc_type = spawns[static_cast<std::size_t>( Cmp::RandomInt( 0, static_cast<int>( spawns.size() ) - 1 ).gen() )];
    get_systems_event_queue().trigger( Events::CreateNpcEvent( npc_type, Cmp::Position( wall_pos_cmp.position, Constants::kGridSizePxF ) ) );
    SPDLOG_DEBUG( "Rotten wall crumbled at ({}, {}), releasing {}", wall_pos_cmp.position.x, wall_pos_cmp.position.y, npc_type );
  }
}

std::pair<entt::entity, Cmp::Crypt::RoomStart &> CryptSystem::get_crypt_room_start()
{
  auto start_room_view = reg().view<Cmp::Crypt::RoomStart>();
  if ( start_room_view.front() == entt::null ) throw std::runtime_error( "CryptSystem::get_crypt_room_start - Unable to get Cmp::Crypt::RoomStart" );
  return { start_room_view.front(), reg().get<Cmp::Crypt::RoomStart>( start_room_view.front() ) };
}

std::pair<entt::entity, Cmp::Crypt::RoomEnd &> CryptSystem::get_crypt_room_end()
{
  auto end_room_view = reg().view<Cmp::Crypt::RoomEnd>();
  if ( end_room_view.front() == entt::null ) throw std::runtime_error( "CryptSystem::get_crypt_room_end - Unable to get Cmp::Crypt::RoomEnd" );
  return { end_room_view.front(), reg().get<Cmp::Crypt::RoomEnd>( end_room_view.front() ) };
}

} // namespace Game::Sys