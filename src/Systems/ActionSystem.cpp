
#include <Audio/SoundBank.hpp>
#include <Components/AbsoluteAlpha.hpp>
#include <Components/AnimData.hpp>
#include <Components/DestroyedObstacle.hpp>
#include <Components/FractalCurve.hpp>
#include <Components/Grave/CurseTablet.hpp>
#include <Components/Inventory/WearLevel.hpp>
#include <Components/LootContainer.hpp>
#include <Components/Moveable.hpp>
#include <Components/Npc/Adder.hpp>
#include <Components/Npc/Ghost.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Npc/Skeleton.hpp>
#include <Components/Npc/SpawnMeleeGrace.hpp>
#include <Components/Obstacle.hpp>
#include <Components/Persistent/DiggingDamagePerHit.hpp>
#include <Components/Persistent/MeleeHitCooldown.hpp>
#include <Components/Persistent/ShovelObstacleDigWear.hpp>
#include <Components/Persistent/ShovelPotSmashWear.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Player/DiggingTimer.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/SelectedPosition.hpp>
#include <Components/UUID.hpp>
#include <Events/DestroyLootContainerEvent.hpp>
#include <Events/DestroyNpcEvent.hpp>
#include <Events/DestroyitemEvent.hpp>
#include <Events/PlayerActionEvent.hpp>
#include <Events/UpdateDmgEvent.hpp>
#include <Events/WeaponHitEvent.hpp>
#include <Factory/BombFactory.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <Factory/ParticleFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Mouse.hpp>
#include <Systems/ActionSystem.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderSystem.hpp>
#include <Systems/Stores/StoreKey.hpp>
#include <Utils/Obstacle.hpp>
#include <Utils/Collision.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Fractal.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Maths.hpp>
#include <Utils/Optimizations.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <SFML/Audio/Sound.hpp>
#include <SFML/System/Time.hpp>
#include <algorithm>
#include <cmath>
#include <entt/entity/entity.hpp>
#include <entt/entity/fwd.hpp>
#include <numbers>
#include <spdlog/spdlog.h>

namespace Game::Sys
{

ActionSystem::ActionSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseSystem( reg, window, sound_bank )
{
  // The entt::dispatcher is independent of the registry, so it is safe to bind event handlers in the constructor
  std::ignore = get_systems_event_queue().sink<Events::PlayerActionEvent>().connect<&ActionSystem::on_player_action>( this );
  SPDLOG_DEBUG( "ActionSystem initialized" );
}

void ActionSystem::update( [[maybe_unused]] sf::Time dt )
{
  // destroy particle sprite entities once all their particles have expired
  Factory::Particle::delete_expired_particle_sprites( reg(), "graveyard.obstacle.particle.dig" );

  // the attack that spawned a centred NPC is over once the button is released, so melee may hit it again. Polled rather
  // than event driven so it works in every scene, and a spawn made without the button held is cleared straight away
  if ( not sf::Mouse::isButtonPressed( sf::Mouse::Button::Left ) ) { reg().clear<Cmp::Npc::SpawnMeleeGrace>(); }

  // abort if still in cooldown
  if ( auto *digging_timer = reg().try_get<Cmp::Player::DiggingTimer>( Utils::Player::get_entity( reg() ) ) ) *digging_timer += dt;
  if ( Utils::Player::is_digging_on_cooldown( reg() ) ) { return; }
}

void ActionSystem::on_player_action( const Events::PlayerActionEvent &event )
{

  if ( event.action == Events::PlayerActionEvent::GameActions::DIG )
  {
    check_player_dig_obstacle_collision();
    check_player_smash_pot();
    check_player_smash_tablet();
  }
  else if ( event.action == Events::PlayerActionEvent::GameActions::SMASH_POT ) { check_player_smash_pot(); }
  else if ( event.action == Game::Events::PlayerActionEvent::GameActions::ATTACK ) { check_player_melee_npc_kill(); }
  else if ( event.action == Events::PlayerActionEvent::GameActions::SELECT_POSITION ) { select_moveable_obstacle(); }
  else if ( event.action == Events::PlayerActionEvent::GameActions::DESELECT_POSITION ) { Utils::reset_all_selected_positions( reg() ); }
}

template <typename ShovelWear>
void ActionSystem::apply_tool_wear()
{
  // already broken: no further wear, otherwise the break sound replays on every hit
  if ( Utils::Player::get_inventory_wear_level( reg() ) <= 0 ) { return; }

  auto [_, inventory_type, _] = Utils::Player::get_inventory( reg() );
  if ( inventory_type != "item.shovel" ) { return; }
  const float dmg = Sys::PersistSystem::get<ShovelWear>( reg() ).get_value();
  Utils::Player::wear_shovel( reg(), dmg );
}

void ActionSystem::check_player_dig_obstacle_collision()
{

  auto [_, inventory_item, _] = Utils::Player::get_inventory( reg() );
  if ( inventory_item != "item.shovel" ) return;

  // a broken shovel is useless
  if ( Utils::Player::get_inventory_wear_level( reg() ) <= 0 ) { return; }

  // abort if still in cooldown
  if ( Utils::Player::is_digging_on_cooldown( reg() ) ) { return; }

  // Cooldown has expired: Remove any existing SelectedPosition components from the registry
  Utils::reset_all_selected_positions( reg() );

  auto mouse_position_bounds = Utils::get_mouse_bounds_in_gameview( m_window, RenderSystem::get_world_view() );

  // find the mouse-selected obstacle the player is next to and facing. Hit it after the view loop: a hit can remove
  // obstacles
  entt::entity target_entt = entt::null;
  auto position_view = reg().view<Cmp::Position, Cmp::Obstacle, Cmp::AbsoluteAlpha, Cmp::AnimData, Cmp::UUID>( entt::exclude<Cmp::SelectedPosition> );
  for ( auto [obstacle_entt, obstacle_pos_cmp, obstacle_cmp, obstacle_alpha_cmp, obstacle_anim_cmp, obstacle_uuid_cmp] : position_view.each() )
  {
    if ( not obstacle_anim_cmp.m_sprite_type.contains( ".main" ) ) continue;

    // Every ".main" obstacle has a cap, drawn in the cell above it, and from the front-facing view the player sees
    // obstacle and cap as one continuous shape - so a click on either must select this obstacle. The cap's drawn rect
    // comes from this obstacle's own Position, so the cap of a different obstacle stacked above can never pick it.
    const bool mouse_over_obstacle_or_cap = mouse_position_bounds.findIntersection( obstacle_pos_cmp ) or
                                            mouse_position_bounds.findIntersection( Utils::Obstacle::cap_drawn_rect( obstacle_pos_cmp ) );
    if ( not mouse_over_obstacle_or_cap ) continue;

    // check player is near obstacle that was mouse-selected
    if ( not Utils::Player::is_player_near( reg(), obstacle_pos_cmp ) ) continue;

    // check player is facing the obstacle
    if ( not Utils::Player::get_projected_position( reg() ).findIntersection( obstacle_pos_cmp ) ) continue;

    target_entt = obstacle_entt;
    break;
  }

  if ( target_entt != entt::null )
  {
    auto reserved_sm = m_reserved_sm.lock();
    if ( not reserved_sm ) return;

    // We are in proximity to an entity that is a candidate for a new SelectedPosition component.
    // Add a new SelectedPosition component to the entity
    const Cmp::Position target_pos_cmp = reg().get<Cmp::Position>( target_entt );
    reg().emplace_or_replace<Cmp::SelectedPosition>( target_entt, target_pos_cmp.position );
    reg().emplace_or_replace<Cmp::Player::DiggingTimer>( Utils::Player::get_entity( reg() ) );

    // one swing wears the shovel once, however many obstacles it hits
    apply_tool_wear<Cmp::Persist::ShovelObstacleDigWear>();

    for ( const entt::entity obstacle_entt : dig_footprint( target_entt, target_pos_cmp ) )
    {
      dig_obstacle_hit( obstacle_entt, reserved_sm );
    }
  }

  play_melee_sound();
}

std::vector<entt::entity> ActionSystem::dig_footprint( entt::entity target_entt, const Cmp::Position &target_pos_cmp )
{
  std::vector<entt::entity> struck{ target_entt };
  if ( not Utils::Player::has_weapon_mod_effect( reg(), Cmp::Player::WeaponModEffect::WIDE_FOOTPRINT ) ) return struck;

  const sf::FloatRect footprint = Utils::Grid::expanded_px( target_pos_cmp, 1 );
  for ( auto [obstacle_entt, obstacle_pos_cmp, obstacle_cmp, obstacle_alpha_cmp, obstacle_anim_cmp, obstacle_uuid_cmp] :
        reg().view<Cmp::Position, Cmp::Obstacle, Cmp::AbsoluteAlpha, Cmp::AnimData, Cmp::UUID>().each() )
  {
    if ( obstacle_entt == target_entt or not obstacle_anim_cmp.m_sprite_type.contains( ".main" ) ) continue;
    if ( footprint.findIntersection( obstacle_pos_cmp ) ) struck.push_back( obstacle_entt );
  }
  return struck;
}

void ActionSystem::dig_obstacle_hit( entt::entity obstacle_entt, const PathFinding::SpatialHashGridSharedPtr &reserved_sm )
{
  // a hit on an earlier obstacle of the same swing may have removed this one
  if ( not reg().valid( obstacle_entt ) or not reg().all_of<Cmp::Obstacle, Cmp::Position, Cmp::UUID>( obstacle_entt ) ) return;
  auto &obstacle_cmp = reg().get<Cmp::Obstacle>( obstacle_entt );
  // copied: removing the obstacle below invalidates the references
  Cmp::Position obstacle_pos_cmp = reg().get<Cmp::Position>( obstacle_entt );
  const Cmp::UUID obstacle_uuid_cmp = reg().get<Cmp::UUID>( obstacle_entt );

  // a one shot weapon mod breaks the obstacle outright
  constexpr int kObstacleBreakDamage = 100;
  if ( Utils::Player::has_weapon_mod_effect( reg(), Cmp::Player::WeaponModEffect::ONE_SHOT ) ) { obstacle_cmp.damage = kObstacleBreakDamage; }
  else
  {
    // calculate new alpha value and apply to the current obstacle and any obstacle with matching UUID (cap sprite obstacles)
    const auto damage_per_hit = Sys::PersistSystem::get<Cmp::Persist::DiggingDamagePerHit>( reg() ).get_value();
    obstacle_cmp.damage += damage_per_hit;
  }

  // Destroy the obstacle?
  if ( obstacle_cmp.damage >= kObstacleBreakDamage )
  {
    // select the final smash sound
    m_sound_bank.get_effect( "pickaxe_final" ).play();

    // replace the obstacle with a detonated component
    Factory::Obstacle::remove_obstacle( reg(), obstacle_entt, Factory::Obstacle::DeleteExtras::Yes, reserved_sm );
    Factory::Obstacle::remove_dig_cracks( reg(), obstacle_uuid_cmp );
    // skip if a detonated entity already occupies this position (e.g. overlapping blast patterns)
    bool already_detonated = false;
    Utils::Collision::for_each_intersect<Cmp::DestroyedObstacle>(
        reg(), obstacle_pos_cmp, [&]( entt::entity, Cmp::DestroyedObstacle &, Cmp::Position & ) { already_detonated = true; } );
    if ( not already_detonated ) { Factory::Bomb::add_detonated( reg(), obstacle_entt, obstacle_pos_cmp ); }

    // add the position to the spatial grid so it can be used in pathfinding
    if ( PathFinding::SpatialHashGridSharedPtr pathfinding_navmesh = m_npc_navmesh.lock() ) pathfinding_navmesh->insert( obstacle_entt, obstacle_pos_cmp );
    if ( PathFinding::SpatialHashGridSharedPtr ghost_navmesh = m_ghost_navmesh.lock() ) ghost_navmesh->insert( obstacle_entt, obstacle_pos_cmp );
    if ( PathFinding::SpatialHashGridSharedPtr player_navmesh = m_player_navmesh.lock() ) player_navmesh->insert( obstacle_entt, obstacle_pos_cmp );

    Factory::Obstacle::add_dig_break_effects( reg(), obstacle_pos_cmp );
  }
  else
  {
    // select all pickaxe sounds except the final smash sound
    Cmp::RandomInt random_picker( 1, 6 );
    m_sound_bank.get_effect( "pickaxe" + std::to_string( random_picker.gen() ) ).play();

    Factory::Obstacle::add_dig_hit_effects( reg(), obstacle_pos_cmp, obstacle_uuid_cmp );
  }
}

void ActionSystem::check_player_smash_pot()
{

  auto [_, inventory_slot_type, _] = Utils::Player::get_inventory( reg() );
  if ( inventory_slot_type != "item.shovel" ) { return; }

  // a broken shovel is useless
  if ( Utils::Player::get_inventory_wear_level( reg() ) <= 0 ) { return; }

  // abort if still in cooldown
  if ( Utils::Player::is_digging_on_cooldown( reg() ) ) { return; }

  auto mouse_position_bounds = Utils::get_mouse_bounds_in_gameview( m_window, RenderSystem::get_world_view() );
  entt::entity smashed_loot_entity = entt::null;

  // Cmp::LootContainer is an empty tag type, so the view yields only the entity and its Cmp::Position
  for ( auto [loot_entity, loot_container_pos] : reg().view<Cmp::LootContainer, Cmp::Position>().each() )
  {
    if ( mouse_position_bounds.findIntersection( loot_container_pos ) )
    {
      SPDLOG_DEBUG( "Found lootable entity at position: [{}, {}]!", loot_container_pos.position.x, loot_container_pos.position.y );

      // check player is near obstacle that was mouse-selected
      if ( not Utils::Player::is_player_near( reg(), loot_container_pos ) ) continue;

      // check player is facing the obstacle
      if ( not Utils::Player::get_projected_position( reg() ).findIntersection( loot_container_pos ) ) continue;

      reg().emplace_or_replace<Cmp::Player::DiggingTimer>( Utils::Player::get_entity( reg() ) );

      apply_tool_wear<Cmp::Persist::ShovelPotSmashWear>();

      // wait until we're outside of the view loop to break the container: LootSystem spawns loot with a Cmp::Position
      smashed_loot_entity = loot_entity;
      break;
    }
  }

  if ( smashed_loot_entity != entt::null ) get_systems_event_queue().trigger( Events::DestroyLootContainerEvent( smashed_loot_entity ) );

  play_melee_sound();
}

template <typename NpcType>
void ActionSystem::banish_nearest_npcs( sf::Vector2f origin, int max_count )
{
  // collect first, destroy after: DestroyNpcEvent is triggered synchronously and must not run inside the view loop
  std::vector<std::pair<float, entt::entity>> candidates;
  const auto &world_view = Sys::RenderSystem::get_world_view();
  auto npc_view = reg().view<NpcType, Cmp::Position>();
  for ( auto npc_entt : npc_view )
  {
    const auto &pos_cmp = npc_view.template get<Cmp::Position>( npc_entt );
    if ( not Utils::is_visible_in_view( world_view, pos_cmp ) ) continue;
    candidates.emplace_back( Utils::Maths::getEuclideanDistance( origin, pos_cmp.position ), npc_entt );
  }

  // only the nearest `n` need ordering; nearest-first keeps the banish order stable
  const auto n = std::min<std::ptrdiff_t>( std::max( max_count, 0 ), std::ssize( candidates ) );
  std::partial_sort( candidates.begin(), candidates.begin() + n, candidates.end() );
  for ( const auto &[dist, npc_entt] : std::views::take( candidates, n ) )
  {
    get_systems_event_queue().trigger( Events::DestroyNpcEvent( npc_entt, "sprite.death.anim.banish" ) );
  }
}

void ActionSystem::check_player_smash_tablet()
{

  auto [_, inventory_slot_type, _] = Utils::Player::get_inventory( reg() );
  if ( inventory_slot_type != "item.shovel" ) { return; }

  // a broken shovel is useless
  if ( Utils::Player::get_inventory_wear_level( reg() ) <= 0 ) { return; }

  // abort if still in cooldown
  if ( Utils::Player::is_digging_on_cooldown( reg() ) ) { return; }

  auto mouse_position_bounds = Utils::get_mouse_bounds_in_gameview( m_window, RenderSystem::get_world_view() );

  for ( auto [curse_tablet_entt, curse_tablet_cmp, curse_tablet_pos, curse_tablet_wear_cmp] :
        reg().view<Cmp::Grave::CurseTablet, Cmp::Position, Cmp::Inventory::WearLevel>().each() )
  {
    if ( mouse_position_bounds.findIntersection( curse_tablet_pos ) )
    {
      SPDLOG_DEBUG( "Found curse tablet at position: [{}, {}]!", curse_tablet_pos.position.x, curse_tablet_pos.position.y );

      // check player is near obstacle that was mouse-selected
      if ( not Utils::Player::is_player_near( reg(), curse_tablet_pos ) ) continue;

      // check player is facing the obstacle
      if ( not Utils::Player::get_projected_position( reg() ).findIntersection( curse_tablet_pos ) ) continue;

      reg().emplace_or_replace<Cmp::Player::DiggingTimer>( Utils::Player::get_entity( reg() ) );

      apply_tool_wear<Cmp::Persist::ShovelPotSmashWear>();

      SPDLOG_DEBUG( "Required hits {}", curse_tablet_cmp.m_required_hits );
      const float hit_dmg = 100.f / static_cast<float>( curse_tablet_cmp.m_required_hits );

      // Decide here, before any event fires: ItemSystem silently removes a tablet whose wear reaches 0 (the expiry path),
      // so the breaking hit must not go through UpdateDmgEvent. The epsilon absorbs float error (3 x 33.33.. != 100).
      constexpr float kBreakEpsilon = 0.01f;
      const bool breaks = curse_tablet_wear_cmp.m_level - hit_dmg <= kBreakEpsilon;

      if ( not breaks )
      {
        get_systems_event_queue().trigger( Events::UpdateDmgEvent( curse_tablet_entt, hit_dmg ) );
        Cmp::RandomInt random_picker( 1, 6 );
        m_sound_bank.get_effect( "pickaxe" + std::to_string( random_picker.gen() ) ).play();
      }
      else
      {
        // banish the nearest NPCs of the tablet's type, one per required hit
        const auto origin = Utils::Player::get_position( reg() ).position;
        const int count = curse_tablet_cmp.m_required_hits;
        switch ( curse_tablet_cmp.m_type )
        {
          case Cmp::Grave::CurseTablet::Type::GHOST:
            banish_nearest_npcs<Cmp::Npc::Ghost>( origin, count );
            break;
          case Cmp::Grave::CurseTablet::Type::SKELETON:
            banish_nearest_npcs<Cmp::Npc::Skeleton>( origin, count );
            break;
          case Cmp::Grave::CurseTablet::Type::ADDER:
            banish_nearest_npcs<Cmp::Npc::Adder>( origin, count );
            break;
        }

        auto &sfx = m_sound_bank.get_effect( "pickaxe_final" );
        if ( sfx.getStatus() != sf::Sound::Status::Playing ) m_sound_bank.get_effect( "pickaxe_final" ).play();
        auto pot_particle_uuid = Cmp::UUID::generate();
        Factory::Particle::add_cursetablet_ps( reg(), "graveyard.cursetablet.particle.dig", 20, 2.f, 50.f, 10.f, pot_particle_uuid,
                                               curse_tablet_pos.position, curse_tablet_pos.position.y );
        get_systems_event_queue().trigger( Events::DestroyItemEvent( curse_tablet_entt ) );
      }

      break;
    }
  }

  play_melee_sound();
}

void ActionSystem::check_player_melee_npc_kill()
{
  PathFinding::SpatialHashGridSharedPtr pathfinding_navmesh = m_npc_navmesh.lock();
  if ( not pathfinding_navmesh ) return;

  auto [_, inventory_slot_type, _] = Utils::Player::get_inventory( reg() );
  if ( inventory_slot_type != "item.shovel" ) { return; }

  if ( Utils::Player::get_inventory_wear_level( reg() ) <= 0 ) { return; }

  // this runs every frame the attack button is held, so space the hits out
  const float hit_cooldown = Sys::PersistSystem::get<Cmp::Persist::MeleeHitCooldown>( reg() ).get_value();
  if ( m_melee_hit_clock.getElapsedTime().asSeconds() < hit_cooldown ) { return; }

  // Remove any existing SelectedPosition from NPCs only — this runs every frame the attack button is
  // held with no cooldown of its own, so clearing the whole registry's SelectedPosition here would
  // also wipe unrelated selections (e.g. the obstacle currently being dug) set by other systems
  auto selected_position_view = reg().view<Cmp::SelectedPosition, Cmp::Npc::NPC>();
  for ( auto [existing_sel_entity, sel_cmp, npc_cmp] : selected_position_view.each() )
  {
    reg().remove<Cmp::SelectedPosition>( existing_sel_entity );
  }

  // Iterate through all entities with Position and Obstacle components
  auto position_view = reg().view<Cmp::Position, Cmp::Npc::NPC, Cmp::AnimData>( entt::exclude<Cmp::SelectedPosition, Cmp::Npc::SpawnMeleeGrace> );
  SPDLOG_DEBUG( "position_view size: {}", position_view.size_hint() );
  for ( auto [npc_entity, npc_pos_cmp, npc_cmp, anim_cmp] : position_view.each() )
  {
    // only NPCs the shovel can hurt (damage_from_weapon.shovel above 0 in npc.json) can be hit in melee
    if ( npc_cmp.damage_from_weapon.shovel <= 0 ) continue;
    auto mouse_position_bounds = Utils::get_mouse_bounds_in_gameview( m_window, RenderSystem::get_world_view() );
    if ( mouse_position_bounds.findIntersection( npc_pos_cmp ) )
    {
      SPDLOG_DEBUG( "Found NPC entity at position: [{}, {}]!", npc_pos_cmp.position.x, npc_pos_cmp.position.y );

      // TODO: check player is facing the obstacle
      // Check player proximity to the entity
      bool player_nearby = false;
      for ( auto [pc_entt, pc_cmp, pc_pos_cmp] : reg().view<Cmp::Player::Character, const Cmp::Position>().each() )
      {
        auto player_hitbox = Cmp::RectBounds::scaled( pc_pos_cmp.position, Constants::kGridSizePxF, 1.5f );
        if ( player_hitbox.findIntersection( npc_pos_cmp ) )
        {
          player_nearby = true;
          break;
        }
      }

      // skip this iteration of the loop if player too far away
      if ( not player_nearby ) { continue; }

      // We are in proximity to an entity that is a candidate for a new SelectedPosition component.
      // Add a new SelectedPosition component to the entity
      reg().emplace_or_replace<Cmp::SelectedPosition>( npc_entity, npc_pos_cmp.position );

      // NpcSystem applies the hit: damage, shovel wear, knockback or death. Hit after the view loop: a hit can kill
      m_melee_hit_clock.restart();
      hit_npcs_in_footprint( npc_entity, npc_pos_cmp );
      return;
    }
  }
}

void ActionSystem::hit_npcs_in_footprint( entt::entity target_entt, const Cmp::Position &target_pos_cmp )
{
  // the target, and with a wide footprint weapon mod every other NPC the shovel can hurt in the cells around it
  std::vector<entt::entity> struck{ target_entt };
  if ( Utils::Player::has_weapon_mod_effect( reg(), Cmp::Player::WeaponModEffect::WIDE_FOOTPRINT ) )
  {
    const sf::FloatRect footprint = Utils::Grid::expanded_px( target_pos_cmp, 1 );
    for ( auto [npc_entt, npc_pos_cmp, npc_cmp] : reg().view<Cmp::Position, Cmp::Npc::NPC>( entt::exclude<Cmp::Npc::SpawnMeleeGrace> ).each() )
    {
      if ( npc_entt == target_entt or npc_cmp.damage_from_weapon.shovel <= 0 ) continue;
      if ( footprint.findIntersection( npc_pos_cmp ) ) struck.push_back( npc_entt );
    }
  }

  const sf::Vector2f player_centre = Utils::Player::get_position( reg() ).getCenter();
  for ( const entt::entity npc_entt : struck )
  {
    // an earlier hit may have killed it (e.g. a death side effect)
    if ( not reg().valid( npc_entt ) ) continue;
    const auto *npc_pos_cmp = reg().try_get<Cmp::Position>( npc_entt );
    if ( not npc_pos_cmp ) continue;
    get_systems_event_queue().trigger( Events::WeaponHitEvent( npc_entt, "item.shovel", npc_pos_cmp->getCenter() - player_centre ) );
  }
}

void ActionSystem::select_moveable_obstacle()
{
  // project one grid position in the direction that the player is currently facing to find the obstacle selection
  auto selected_position = Utils::Player::get_projected_position( reg() );

  // Cmp::Moveable is the authority (it's removed when a block gets stuck in a cobweb); a grid entry would go stale as soon
  // as the block moves
  auto position_view = reg().view<Cmp::Position, Cmp::Obstacle, Cmp::Moveable>( entt::exclude<Cmp::SelectedPosition> );
  for ( auto [obst_entity, obst_pos_cmp, obst_cmp, move_cmp] : position_view.each() )
  {
    if ( selected_position.findIntersection( obst_pos_cmp ) )
    {
      SPDLOG_INFO( "Found moveable entity at position: [{}, {}]!", obst_pos_cmp.position.x, obst_pos_cmp.position.y );
      reg().emplace_or_replace<Cmp::SelectedPosition>( obst_entity, obst_pos_cmp.position );
    }
  }
}

void ActionSystem::play_melee_sound()
{
  // play melee sound if no target
  if ( reg().view<Cmp::SelectedPosition>()->empty() and m_sound_bank.get_effect( "axe_whip" ).getStatus() != sf::Sound::Status::Playing )
  {
    m_sound_bank.get_effect( "axe_whip" ).play();
  }
}

} // namespace Game::Sys