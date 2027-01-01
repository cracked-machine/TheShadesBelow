#include <Audio/SoundBank.hpp>
#include <Components/AnimData.hpp>
#include <Components/Cart/Barrel.hpp>
#include <Components/Direction.hpp>
#include <Components/Inventory/PlayerInventorySlot.hpp>
#include <Components/Inventory/StackCount.hpp>
#include <Components/LastDirection.hpp>
#include <Components/Player/Wealth.hpp>
#include <Components/SceneSettings/CollisionDetection.hpp>
#include <Components/SceneSettings/ContinueAllowed.hpp>
#include <Components/SceneSettings/CurrentScene.hpp>
#include <Components/SceneSettings/Footsteps.hpp>
#include <Components/SceneSettings/FullMapView.hpp>
#include <Components/SceneSettings/Paused.hpp>
#include <Components/SceneSettings/PlayerStartPosition.hpp>
#include <Components/SceneSettings/Shaders.hpp>
#include <Components/SceneSettings/ShowDebugStats.hpp>
#include <Components/SceneSettings/ShowNavmesh.hpp>
#include <Components/SceneSettings/ShowPathFinding.hpp>
#include <Components/ZOrderValue.hpp>
#include <Events/UpdatePlayerPositionEvent.hpp>
#include <Factory/PathfindingFactory.hpp>
#include <Factory/PlayerFactory.hpp>
#include <Factory/ShaderFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <SceneControl/SceneData.hpp>
#include <SceneControl/Scenes/LevelCompleteScene.hpp>
#include <Sprites/FloorMesh.hpp>
#include <Systems/AnimSystem.hpp>
#include <Systems/BaseSystem.hpp>
#include <Systems/FootstepSystem.hpp>
#include <Systems/InventorySystem.hpp>
#include <Systems/ItemSystem.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PlayerSystem.hpp>
#include <Systems/ProcGen/LevelGenerator.hpp>
#include <Systems/Render/DebugOverlaySystem.hpp>
#include <Systems/Render/LevelCompleteOverlaySystem.hpp>
#include <Systems/Render/RenderGameSystem.hpp>
#include <Systems/ShaderSystem.hpp>
#include <Systems/Stores/SystemStore.hpp>
#include <Systems/Threats/NpcSystem.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <SFML/System/Time.hpp>

#include <Systems/Stores/ItemStore.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <ranges>

namespace Game::Scene
{

namespace
{
//! @brief Wealth for each cadaver part in a barrel.
constexpr int kPartWealth = 1;
//! @brief Bonus wealth for each full barrel.
constexpr int kFullBarrelWealth = 2;
//! @brief Wealth for each spare cadaver part in the inventory, as for a part in a barrel.
constexpr int kSparePartWealth = kPartWealth;
//! @brief Wealth for each preserved jar in the inventory.
constexpr int kPreservedJarWealth = 5;
//! @brief The item scored (and consumed) from the inventory.
constexpr const char *kPreservedJars = "item.preservedjar*";
//! @brief Seconds after the last entry before its barrel/item leaves the table and the panels dim.
constexpr float kHandOverDelay = 0.5f;
//! @brief Tally entries counted per second.
constexpr float kTallyEntryHz = 1.f;
//! @brief Seconds per flash of the continue prompt: shown for the first half, hidden for the second.
constexpr float kContinueFlashPeriod = 1.f;
} // namespace

void LevelCompleteScene::on_init()
{
  auto &persistent_sys = m_sys.find<Sys::Store::Type::PersistSystem>();
  persistent_sys.initialize_component_registry();
  persistent_sys.load_state();

  m_scene_data = std::make_shared<SceneData>( "res/scenes/levelcomplete.json" );

  auto scene_settings_entt = m_reg.create();
  m_reg.emplace_or_replace<Cmp::SceneSettings::CurrentScene>( scene_settings_entt, Cmp::SceneSettings::SceneId::LEVEL_COMPLETE );
  m_reg.emplace_or_replace<Cmp::SceneSettings::CollisionDetection>( scene_settings_entt, true );
  m_reg.emplace_or_replace<Cmp::SceneSettings::ShowPathFinding>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::ShowNavmesh>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::FullMapView>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::ShowDebugStats>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::Paused>( scene_settings_entt, Cmp::SceneSettings::Paused::Reason::NONE );
  m_reg.emplace_or_replace<Cmp::SceneSettings::Shaders>( scene_settings_entt, true );
  m_reg.emplace_or_replace<Cmp::SceneSettings::Footsteps>( scene_settings_entt, false, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::ContinueAllowed>( scene_settings_entt, false );
  m_reg.emplace_or_replace<Cmp::SceneSettings::PlayerStartPosition>( scene_settings_entt, m_scene_data->get_player_start_position() );

  auto [map_size_grid, map_size_pixel] = m_scene_data->map_size();
  m_room_centre = map_size_pixel / 2.f;
  Factory::Shader::add_night_static( m_sys.find<Sys::Store::Type::ShaderSystem>(), map_size_pixel );

  // Positions reserved from procgen/algorithmic changes. Must exist before generation starts.
  m_reserved_sm = std::make_shared<PathFinding::SpatialHashGrid>();
  m_item_sm = std::make_shared<PathFinding::SpatialHashGrid>();
  m_sys.find<Sys::Store::Type::ItemSystem>().init( m_reserved_sm, m_item_sm );

  // walls, the table and Dr Knox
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
}

void LevelCompleteScene::on_enter()
{
  SPDLOG_DEBUG( "Entering {}", get_name() );
  auto &persistent_sys = m_sys.find<Sys::Store::Type::PersistSystem>();
  persistent_sys.initialize_component_registry();
  persistent_sys.load_state();
  m_sound_bank.stop_all();

  auto &render_game_sys = m_sys.find<Sys::Store::Type::RenderGameSystem>();
  render_game_sys.init_world_view();
  render_game_sys.lock_camera( m_room_centre );

  // the player is moved through PlayerSystem, which needs this scene's navmeshes to keep them in sync
  reinit_navmesh();

  if ( m_just_spawned )
  {
    Sys::BaseSystem::get_systems_event_queue().trigger(
        Events::UpdatePlayerPositionEvent( Utils::scene_setting<Cmp::SceneSettings::PlayerStartPosition>( m_reg ).position )
    );
    m_just_spawned = false;
  }

  // face the table. PlayerSystem never runs here, so set the standing sprite directly.
  Utils::Player::get_last_direction( m_reg ) = Cmp::LastDirection( { 1.f, 0.f } );
  auto &anim_cmp = m_reg.get<Cmp::AnimData>( Utils::Player::get_entity( m_reg ) );
  anim_cmp.m_sprite_type = "sprite.player.walk.east";
  anim_cmp.m_flip_x = false;
  anim_cmp.m_current_frame = 0;
  anim_cmp.m_enabled = false;
  hold_player();

  build_tally();
}

void LevelCompleteScene::on_exit()
{
  SPDLOG_DEBUG( "Exiting {}", get_name() );
  m_sys.find<Sys::Store::Type::FootstepSystem>().stop_footsteps_sound();
  m_sys.find<Sys::Store::Type::RenderGameSystem>().unlock_camera();
  // the barrels end with this scene: the next level's graveyard creates its own
  auto barrel_view = m_reg.view<Cmp::Cart::Barrel>();
  m_reg.destroy( barrel_view.begin(), barrel_view.end() );
  m_reg.clear();
}

void LevelCompleteScene::build_tally()
{
  m_barrels.clear();
  for ( auto [barrel_entt, barrel_cmp] : m_reg.view<Cmp::Cart::Barrel>().each() )
  {
    m_barrels.push_back( barrel_cmp );
  }
  // barrels fill from the left (see Sys::CartHorseSystem::transfer_selected_item()), so a barrel always holds at least
  // the parts of the barrel to its right. Restore that order, whatever order the transfer left the entities in.
  std::ranges::stable_sort( m_barrels, std::ranges::greater{}, []( const Cmp::Cart::Barrel &barrel ) { return barrel.filled_count(); } );

  m_tally_entries.clear();
  for ( std::size_t barrel_idx = 0; barrel_idx < m_barrels.size(); ++barrel_idx )
  {
    const auto &barrel = m_barrels.at( barrel_idx );
    for ( std::size_t part_idx = 0; part_idx < barrel.size(); ++part_idx )
    {
      if ( barrel.has( part_idx ) )
      {
        m_tally_entries.push_back( { .type = TallyEntry::Type::BARREL_PART, .barrel = barrel_idx, .part = part_idx } );
      }
    }
    if ( barrel.is_full() ) { m_tally_entries.push_back( { .type = TallyEntry::Type::FULL_BARREL, .barrel = barrel_idx } ); }
  }

  // items held in a slot, counting a stack as its size
  auto slot_item_count = [this]( entt::entity slot_entt )
  {
    const auto *stack_cmp = m_reg.try_get<Cmp::Inventory::StackCount>( slot_entt );
    return stack_cmp ? static_cast<std::size_t>( std::max( stack_cmp->m_count, 1 ) ) : std::size_t{ 1 };
  };

  // an entry for the slot's item, keeping the frame the item has in the inventory
  auto slot_entry = [this]( TallyEntry::Type type, entt::entity slot_entt, const Cmp::PlayerInventorySlot &slot_cmp ) -> TallyEntry
  {
    const auto *anim_cmp = m_reg.try_get<Cmp::AnimData>( slot_entt );
    const std::size_t sprite_index = anim_cmp ? anim_cmp->getFrameIndexOffset() : slot_cmp.m_item->icon_sprite_index();
    return { .type = type, .item = slot_cmp.m_item->item_type, .sprite_index = sprite_index };
  };

  // jars: one entry per jar held (a stack counts as its size)
  const auto jar_items = Sys::ItemStore::instance().get_item_matches( kPreservedJars );
  for ( auto [slot_entt, slot_cmp] : m_reg.view<Cmp::PlayerInventorySlot>().each() )
  {
    if ( slot_cmp.empty() or not std::ranges::contains( jar_items, slot_cmp.m_item->item_type ) ) continue;
    m_tally_entries.insert( m_tally_entries.end(), slot_item_count( slot_entt ), slot_entry( TallyEntry::Type::INVENTORY_JAR, slot_entt, slot_cmp ) );
  }

  // spare cadaver parts: any not put in a barrel. One entry per part, in the barrel's scoring order, scoring every item of
  // that part held across the inventory as one stack.
  const Cmp::Cart::Barrel empty_barrel;
  for ( const auto &[part_sprite, part_filled] : empty_barrel )
  {
    std::optional<TallyEntry> stack;
    for ( auto [slot_entt, slot_cmp] : m_reg.view<Cmp::PlayerInventorySlot>().each() )
    {
      if ( slot_cmp.empty() or slot_cmp.m_item->sprite_type.str() != part_sprite ) continue;
      if ( not stack )
      {
        stack = slot_entry( TallyEntry::Type::INVENTORY_PART, slot_entt, slot_cmp );
        stack->count = 0;
      }
      stack->count += slot_item_count( slot_entt );
    }
    if ( stack ) { m_tally_entries.push_back( *stack ); }
  }

  m_next_entry = 0;
  m_scorecheck_accumulator = sf::Time::Zero;
  Utils::scene_setting<Cmp::SceneSettings::ContinueAllowed>( m_reg ).value = false;
}

Sys::LevelCompleteOverlaySystem::Icon LevelCompleteScene::TallyEntry::icon() const
{
  return { .sprite = Sys::ItemStore::instance().get( item ).sprite_type, .sprite_index = sprite_index };
}

int LevelCompleteScene::counted( TallyEntry::Type type ) const
{
  return static_cast<int>( std::ranges::count( m_tally_entries | std::views::take( m_next_entry ), type, &TallyEntry::type ) );
}

int LevelCompleteScene::counted_items( TallyEntry::Type type ) const
{
  std::size_t items = 0;
  for ( const TallyEntry &entry : m_tally_entries | std::views::take( m_next_entry ) )
  {
    if ( entry.type == type ) { items += entry.count; }
  }
  return static_cast<int>( items );
}

bool LevelCompleteScene::tally_finished() const
{
  return m_next_entry >= m_tally_entries.size() and m_scorecheck_accumulator.asSeconds() >= kHandOverDelay;
}

std::optional<Sys::LevelCompleteOverlaySystem::TallyPulse> LevelCompleteScene::tally_pulse() const
{
  using Overlay = Sys::LevelCompleteOverlaySystem;
  if ( m_next_entry == 0 ) { return std::nullopt; }

  // full colour as the entry is counted, fading to white by the time the next one is
  const float strength = std::clamp( 1.f - ( m_scorecheck_accumulator.asSeconds() * kTallyEntryHz ), 0.f, 1.f );
  const TallyEntry &entry = m_tally_entries.at( m_next_entry - 1 );
  switch ( entry.type )
  {
    case TallyEntry::Type::BARREL_PART:
      return Overlay::TallyPulse{
          .row = Overlay::kPartsRow,
          .colour = Overlay::kTallyHighlight,
          .strength = strength,
      };
    case TallyEntry::Type::FULL_BARREL:
      return Overlay::TallyPulse{
          .row = Overlay::kFullBarrelsRow,
          .colour = Overlay::kTallyHighlight,
          .strength = strength,
      };
    case TallyEntry::Type::INVENTORY_JAR:
      return Overlay::TallyPulse{
          .row = Overlay::kJarsRow,
          .colour = Overlay::kTallyHighlight,
          .strength = strength,
      };
    case TallyEntry::Type::INVENTORY_PART:
      return Overlay::TallyPulse{
          .row = Overlay::kSparePartsRow,
          .colour = Overlay::kSpareHighlight,
          .strength = strength,
      };
  }
  return std::nullopt;
}

void LevelCompleteScene::count_next_entry()
{
  const TallyEntry &entry = m_tally_entries.at( m_next_entry++ );
  int added = 0;
  switch ( entry.type )
  {
    case TallyEntry::Type::BARREL_PART:
      added = kPartWealth;
      break;
    case TallyEntry::Type::FULL_BARREL:
      added = kFullBarrelWealth;
      break;
    case TallyEntry::Type::INVENTORY_JAR:
      added = kPreservedJarWealth;
      Factory::Player::destroy_inventory( m_reg, entry.item );
      break;
    case TallyEntry::Type::INVENTORY_PART:
      // the whole stack at once
      added = kSparePartWealth * static_cast<int>( entry.count );
      for ( std::size_t idx = 0; idx < entry.count; ++idx )
      {
        Factory::Player::destroy_inventory( m_reg, entry.item );
      }
      break;
  }
  Utils::Player::get_wealth( m_reg ).wealth += added;
  m_sound_bank.get_effect( "get_loot" ).play();
}

void LevelCompleteScene::do_update( sf::Time dt )
{
  hold_player();
  m_sys.find<Sys::Store::Type::FootstepSystem>().stop_footsteps_sound();

  // the accumulator only restarts when an entry is counted, so once everything is counted it keeps counting up (see
  // kHandOverDelay) rather than flicking back to the last entry every second
  m_scorecheck_accumulator += dt;
  if ( m_next_entry < m_tally_entries.size() and m_scorecheck_accumulator.asSeconds() >= 1.f / kTallyEntryHz )
  {
    count_next_entry();
    m_scorecheck_accumulator = sf::Time::Zero;
  }
  // SceneInputRouter ignores the continue key until the tally has finished
  Utils::scene_setting<Cmp::SceneSettings::ContinueAllowed>( m_reg ).value = tally_finished();

  m_sys.find<Sys::Store::Type::AnimSystem>().update( dt );
  m_sys.find<Sys::Store::Type::ShaderSystem>().update( dt, false );
  m_sys.find<Sys::Store::Type::RenderGameSystem>().update_camera( dt, m_scene_data->map_size().second );
  m_sys.find<Sys::Store::Type::RenderGameSystem>().render_game( dt );

  render( dt );
}

void LevelCompleteScene::hold_player()
{
  // PlayerSystem::update() is never called in this scene, so nothing moves the player; also drop any held direction
  Utils::Player::get_direction( m_reg ) = Cmp::Direction{ { 0.f, 0.f } };
}

std::pair<std::optional<Sys::LevelCompleteOverlaySystem::Icon>, sf::Color> LevelCompleteScene::table_item() const
{
  const sf::Color highlight = Sys::LevelCompleteOverlaySystem::kTallyHighlight;
  // nothing handed over yet, or the last item has gone to Dr Knox
  if ( m_next_entry == 0 ) { return { std::nullopt, highlight }; }
  if ( tally_finished() ) { return { std::nullopt, highlight }; }

  // one item at a time: the one being counted
  const TallyEntry &entry = m_tally_entries.at( m_next_entry - 1 );
  switch ( entry.type )
  {
    case TallyEntry::Type::BARREL_PART:
      return { Sys::LevelCompleteOverlaySystem::Icon{ .sprite = Sys::SpriteKey( Cmp::Cart::Barrel{}.name( entry.part ) ) }, highlight };
    case TallyEntry::Type::FULL_BARREL:
      // the bonus has no item of its own: the table is clear while the cart panel highlights the whole barrel
      return { std::nullopt, highlight };
    case TallyEntry::Type::INVENTORY_JAR:
      return { entry.icon(), highlight };
    case TallyEntry::Type::INVENTORY_PART:
      return { entry.icon(), Sys::LevelCompleteOverlaySystem::kSpareHighlight };
  }
  return { std::nullopt, highlight };
}

void LevelCompleteScene::render( sf::Time dt )
{
  // highlight the entry just counted (m_next_entry - 1); everything before it is counted
  using BarrelProgress = Sys::LevelCompleteOverlaySystem::BarrelProgress;
  using IconProgress = Sys::LevelCompleteOverlaySystem::IconProgress;
  using Icon = Sys::LevelCompleteOverlaySystem::Icon;

  // the inventory rows: every jar/spare part held on arrival; they stay drawn after they are consumed
  std::vector<Icon> jar_icons;
  std::vector<Icon> spare_icons;
  for ( const TallyEntry &entry : m_tally_entries )
  {
    if ( entry.type == TallyEntry::Type::INVENTORY_JAR ) { jar_icons.push_back( entry.icon() ); }
    else if ( entry.type == TallyEntry::Type::INVENTORY_PART ) { spare_icons.push_back( entry.icon() ); }
  }

  std::optional<BarrelProgress> barrel_progress;
  std::optional<IconProgress> jar_progress;
  std::optional<IconProgress> spare_progress;
  if ( m_next_entry > 0 )
  {
    const TallyEntry &entry = m_tally_entries.at( m_next_entry - 1 );
    switch ( entry.type )
    {
      case TallyEntry::Type::BARREL_PART:
        barrel_progress = BarrelProgress{ .barrel = entry.barrel, .slot = entry.part };
        break;
      case TallyEntry::Type::FULL_BARREL:
        barrel_progress = BarrelProgress{ .barrel = entry.barrel, .whole_barrel = true };
        break;
      case TallyEntry::Type::INVENTORY_JAR:
        barrel_progress = BarrelProgress{ .barrel = m_barrels.size() };
        jar_progress = IconProgress{ .current = static_cast<std::size_t>( counted( TallyEntry::Type::INVENTORY_JAR ) - 1 ) };
        break;
      case TallyEntry::Type::INVENTORY_PART:
        barrel_progress = BarrelProgress{ .barrel = m_barrels.size() };
        jar_progress = IconProgress{ .current = jar_icons.size() };
        spare_progress = IconProgress{ .current = static_cast<std::size_t>( counted( TallyEntry::Type::INVENTORY_PART ) - 1 ) };
        break;
    }
    // once everything is counted, dim the lot rather than leave the last entry highlighted
    if ( tally_finished() )
    {
      barrel_progress = BarrelProgress{ .barrel = m_barrels.size() };
      jar_progress = IconProgress{ .current = jar_icons.size() };
      spare_progress = IconProgress{ .current = spare_icons.size() };
    }
  }

  using IconRow = Sys::LevelCompleteOverlaySystem::IconRow;
  const std::array<IconRow, 2> icon_rows{ {
      { .icons = jar_icons, .progress = jar_progress },
      { .icons = spare_icons, .progress = spare_progress, .highlight = Sys::LevelCompleteOverlaySystem::kSpareHighlight },
  } };

  const auto [item, item_highlight] = table_item();
  // once the tally has finished, flash the continue prompt once a second: shown for the first half of each second. The
  // accumulator keeps counting up after the last entry, see do_update().
  const float since_finished = m_scorecheck_accumulator.asSeconds() - kHandOverDelay;
  const bool show_continue = tally_finished() and std::fmod( since_finished, kContinueFlashPeriod ) < kContinueFlashPeriod / 2.f;
  auto &overlay_sys = m_sys.find<Sys::Store::Type::LevelCompleteOverlaySystem>();
  overlay_sys.render(
      dt,
      {
          .barrels = m_barrels,
          .barrel_progress = barrel_progress,
          .icon_rows = icon_rows,
          .counts =
              {
                  .barrel_parts = counted_items( TallyEntry::Type::BARREL_PART ),
                  .full_barrels = counted_items( TallyEntry::Type::FULL_BARREL ),
                  .inventory_jars = counted_items( TallyEntry::Type::INVENTORY_JAR ),
                  .inventory_parts = counted_items( TallyEntry::Type::INVENTORY_PART ),
              },
          .tally_pulse = tally_pulse(),
          .table_item = item,
          .table_highlight = item_highlight,
          .show_continue = show_continue,
      }
  );
}

void LevelCompleteScene::reinit_navmesh()
{
  m_sys.find<Sys::Store::Type::NpcSystem>().init(
      Factory::Npc::NavGrids{
          .blocked = m_generic_npc_navmesh,
          .open = m_open_navmesh,
          .plant_permeable = {},
          .paths_only = {},
      },
      nullptr,
      m_loot_sm,
      m_item_sm
  );
  m_sys.find<Sys::Store::Type::ItemSystem>().init( m_reserved_sm, m_item_sm, m_generic_npc_navmesh, nullptr, m_loot_sm );
  m_sys.find<Sys::Store::Type::InventorySystem>()
      .init( m_generic_npc_navmesh, m_player_navmesh, m_reserved_sm, m_item_sm, m_loot_sm, m_ghost_navmesh );
  m_sys.find<Sys::Store::Type::PlayerSystem>().init( m_generic_npc_navmesh, m_player_navmesh, m_open_navmesh );
  m_sys.find<Sys::Store::Type::DebugOverlaySystem>().init( m_generic_npc_navmesh, m_reserved_sm, m_item_sm, nullptr );
}

entt::registry &LevelCompleteScene::registry()
{
  return m_reg;
}

} // namespace Game::Scene
