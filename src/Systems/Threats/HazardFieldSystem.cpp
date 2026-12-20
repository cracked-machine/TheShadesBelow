#include <Systems/Threats/HazardFieldSystem.hpp>

#include <Components/AnimData.hpp>
#include <Components/Crypt/Chest.hpp>
#include <Components/Crypt/PassageSpikeTrap.hpp>
#include <Components/Hazard/CorruptionCell.hpp>
#include <Components/Hazard/SinkholeCell.hpp>
#include <Components/Inventory/WorldItem.hpp>
#include <Components/Loot.hpp>
#include <Components/LootContainer.hpp>
#include <Components/Npc/Container.hpp>
#include <Components/Npc/NoPathFinding.hpp>
#include <Components/Obstacle.hpp>
#include <Components/ObstacleCap.hpp>
#include <Components/Player/Character.hpp>
#include <Components/SceneSettings/CollisionDetection.hpp>
#include <Components/Stats/PlayerStats.hpp>
#include <Components/Wall.hpp>
#include <Components/WorldTile.hpp>
#include <Components/ZOrderValue.hpp>
#include <Events/DestroyLootEvent.hpp>
#include <Events/DestroyitemEvent.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <Factory/PlantFactory.hpp>
#include <SFML/System/Time.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderGameSystem.hpp>
#include <Systems/Threats/CorruptionHazardSystem.hpp>
#include <Systems/Threats/HazardTraits.hpp>
#include <Systems/Threats/SinkHoleHazardSystem.hpp>
#include <Utils/HazardContact.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Game::Sys
{

namespace Detail
{
//! @brief The components that keep a world position out of HazardFieldSystem::candidate_view(); shared with
//! HazardFieldSystem::in_candidate_view() so the view and the grid lookup can't drift apart.
template <typename HazardType, typename ExcludeHazard>
using CandidateExclude = entt::exclude_t<Cmp::ObstacleCap, Cmp::Wall, Cmp::LootContainer, Cmp::Npc::Container, HazardType, ExcludeHazard>;

//! @brief True if `entity` has any of the components in an entt::exclude_t list.
template <typename... Excluded>
bool has_any_excluded( const entt::registry &reg, entt::entity entity, entt::exclude_t<Excluded...> )
{
  return reg.any_of<Excluded...>( entity );
}

} // namespace Detail

//! @copydoc HazardFieldSystem::HazardFieldSystem(entt::registry&,sf::RenderWindow&,Audio::SoundBank&)
template <ValidHazard HazardType>
HazardFieldSystem<HazardType>::HazardFieldSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : Sys::BaseSystem( reg, window, sound_bank )
{
}

//! @copydoc HazardFieldSystem::configure()
template <ValidHazard HazardType>
void HazardFieldSystem<HazardType>::configure( std::vector<sf::FloatRect> protected_areas )
{
  m_scene = Utils::scene_setting<Cmp::SceneSettings::CurrentScene>( reg() ).id;
  m_protected_areas = std::move( protected_areas );
  m_spread_update_timer = sf::Time::Zero;
  m_warned_orphans = false;
  // this system is shared by every scene: drop any cells indexed from the previous scene's registry
  rebuild_field_sm();
}

//! @copydoc HazardFieldSystem::update()
template <ValidHazard HazardType>
std::vector<sf::Vector2f> HazardFieldSystem<HazardType>::update( sf::Time dt )
{
  auto new_cell_positions = update_hazard_field( dt );
  Utils::Hazard::damage_npcs_entering<HazardType>( reg(), get_systems_event_queue(), Traits::kHazardKind );

  m_dmg_timer += dt;
  static constexpr sf::Time dmg_timeout = sf::seconds( 0.2f );
  if ( m_dmg_timer > dmg_timeout )
  {
    if ( Utils::scene_setting<Cmp::SceneSettings::CollisionDetection>( reg() ).enabled ) { check_player_hazard_field_collision(); }
    m_dmg_timer = sf::Time::Zero;
  }

  return new_cell_positions;
}

//! @copydoc HazardFieldSystem::candidate_view()
template <ValidHazard HazardType>
auto HazardFieldSystem<HazardType>::candidate_view()
{
  // every world tile (Cmp::WorldTile) is a candidate. Obstacle caps sit over a neighbouring world position and are
  // removed implicitly along with their obstacle by Factory::Obstacle::remove_obstacle(); loot/NPC containers and walls
  // are never swallowed. Multiblocks, the exit, the spawn area and world items are excluded via reserved_sm by the callers,
  // and crypt chests via holds_chest().
  return reg().template view<Cmp::WorldTile, Cmp::Position>( Detail::CandidateExclude<HazardType, typename Traits::ExcludeHazard>{} );
}

//! @copydoc HazardFieldSystem::in_candidate_view()
template <ValidHazard HazardType>
bool HazardFieldSystem<HazardType>::in_candidate_view( entt::entity entity )
{
  return reg().valid( entity ) and reg().template all_of<Cmp::WorldTile, Cmp::Position>( entity ) and
         not Detail::has_any_excluded( reg(), entity, Detail::CandidateExclude<HazardType, typename Traits::ExcludeHazard>{} );
}

//! @copydoc HazardFieldSystem::is_candidate()
template <ValidHazard HazardType>
bool HazardFieldSystem<HazardType>::is_candidate( entt::entity entity )
{
  // obstacles: only the main block (caps are handled by candidate_view()); open floor: only if this hazard type spreads onto it
  if ( reg().template all_of<Cmp::Obstacle>( entity ) )
  {
    // crypt walls are obstacles: the crypt field creeps along passages and rooms only
    if ( m_scene == Cmp::SceneSettings::SceneId::CRYPT ) return false;
    const auto *anim_cmp = reg().template try_get<Cmp::AnimData>( entity );
    return anim_cmp and anim_cmp->m_sprite_type.contains( ".main" );
  }
  return Traits::spreads_to_open_floor;
}

//! @copydoc HazardFieldSystem::init_hazard_field()
template <ValidHazard HazardType>
std::vector<sf::Vector2f> HazardFieldSystem<HazardType>::init_hazard_field( std::span<const std::vector<sf::Vector2f>> candidate_sets )
{
  // keep the field index in sync with the registry: re-entering the scene keeps existing fields,
  // a new level starts with none
  rebuild_field_sm();

  std::vector<sf::Vector2f> seeded_positions;
  if ( not reg().template view<typename Traits::FieldType>().empty() ) { return seeded_positions; }

  auto reserved_sm = m_reserved_sm.lock();
  const unsigned long seed = Sys::PersistSystem::get<typename Traits::SeedType>( reg() ).get_value();
  std::mt19937 rng( seed > 0 ? static_cast<std::mt19937::result_type>( seed ) : std::random_device{}() );

  // world tiles (Cmp::WorldTile) that the field may start on, indexed by grid cell - the same rules as spreading
  const auto cell_key = []( sf::Vector2f p )
  {
    return ( static_cast<std::int64_t>( std::floor( p.x / Constants::kGridSizePxF.x ) ) << 32 ) bitor
           static_cast<std::uint32_t>( static_cast<std::int32_t>( std::floor( p.y / Constants::kGridSizePxF.y ) ) );
  };
  std::unordered_map<std::int64_t, entt::entity> seed_cells;
  auto seed_view = candidate_view();
  for ( auto entity : seed_view )
  {
    if ( is_candidate( entity ) ) { seed_cells.emplace( cell_key( seed_view.template get<Cmp::Position>( entity ).position ), entity ); }
  }

  for ( const auto &candidate_set : candidate_sets )
  {
    std::vector<sf::Vector2f> candidates( candidate_set.begin(), candidate_set.end() );
    std::ranges::shuffle( candidates, rng );

    bool seeded = false;
    for ( const auto &candidate : candidates )
    {
      const Cmp::Position candidate_pos( candidate, Constants::kGridSizePxF );
      if ( reserved_sm and not reserved_sm->at( candidate_pos ).empty() ) continue;
      if ( holds_protected_item( candidate_pos ) or in_protected_area( candidate_pos ) or holds_chest( candidate_pos ) ) continue;

      const auto it = seed_cells.find( cell_key( candidate ) );
      if ( it == seed_cells.end() ) continue;
      const auto entity = it->second;
      // a cell seeded by an earlier set in this call is now a hazard cell
      if ( reg().template any_of<HazardType, typename Traits::ExcludeHazard>( entity ) ) continue;

      // copy: promote_to_hazard_cell() may swap-and-pop the Cmp::Position storage
      const Cmp::Position pos = reg().template get<Cmp::Position>( entity );
      const auto field_entt = reg().create();
      reg().template emplace<typename Traits::FieldType>( field_entt );
      promote_to_hazard_cell( entity, pos, reserved_sm, field_entt );
      SPDLOG_INFO( "Added {} to position [{}, {}].", std::string( Traits::sprite_type ), pos.position.x, pos.position.y );
      seeded_positions.push_back( pos.position );
      seeded = true;
      break;
    }
    if ( not seeded )
    {
      SPDLOG_WARN( "No valid position found to seed {} from {} candidates", std::string( Traits::sprite_type ), candidates.size() );
    }
  }

  return seeded_positions;
}

//! @copydoc HazardFieldSystem::promote_to_hazard_cell()
template <ValidHazard HazardType>
void HazardFieldSystem<HazardType>::promote_to_hazard_cell( entt::entity entity, const Cmp::Position pos,
                                                            const PathFinding::SpatialHashGridSharedPtr &reserved_sm,
                                                            entt::entity field_entt )
{
  Factory::Obstacle::remove_obstacle( reg(), entity, Factory::Obstacle::DeleteExtras::Yes, reserved_sm );
  // grass doesn't reserve its cell, so a hazard can seed or spread onto it: the hazard replaces it
  Factory::Plant::destroy_grass_in( reg(), pos );
  // index the hazard cell; BombSystem reads this to only mark (not arm) hazard cells
  if ( auto hazard_sm = m_hazard_sm.lock() ) { hazard_sm->insert( entity, pos ); }
  // open floor is in the NPC navmesh; drop the whole bucket like Cmp::Npc::NoPathFinding does at navmesh build time
  if ( auto npc_navmesh = m_npc_navmesh.lock() ) { npc_navmesh->remove_all( pos ); }
  // clang-format off
  reg().template emplace_or_replace<HazardType>( entity ).field = field_entt;
  reg().template emplace_or_replace<Cmp::AnimData>( entity, Cmp::AnimData::Config{
        .sprite_type =  Sys::SpriteKey( std::string( Traits::sprite_type ) ),
        .enabled = true
  });
  // clang-format on
  reg().template emplace_or_replace<Cmp::ZOrderValue>( entity, pos.position.y - 1.f );
  reg().template emplace_or_replace<Cmp::Npc::NoPathFinding>( entity );

  m_field_sm.insert( entity, pos );
  on_cell_promoted( entity, pos );

  // the field swallows any dropped loot on this cell. at() returns a copy, so LootSystem removing the
  // loot from loot_sm while handling the event can't disturb this loop.
  if ( auto loot_sm = m_loot_sm.lock() )
  {
    for ( auto loot_entt : loot_sm->at( pos ) )
    {
      if ( not reg().valid( loot_entt ) or not reg().template all_of<Cmp::Loot>( loot_entt ) ) continue;
      get_systems_event_queue().trigger( Events::DestroyLootEvent( loot_entt ) );
    }
  }

  // ...and any crypt spike trap: the floor it was set into is gone
  std::vector<entt::entity> swallowed_spikes;
  for ( auto [spike_entt, spike_cmp] : reg().template view<Cmp::Crypt::PassageSpikeTrap>().each() )
  {
    if ( pos.findIntersection( sf::FloatRect( spike_cmp, Constants::kGridSizePxF ) ) ) swallowed_spikes.push_back( spike_entt );
  }
  for ( auto spike_entt : swallowed_spikes )
  {
    reg().destroy( spike_entt );
  }

  // ...and any dropped world item. Quest items never get here: holds_protected_item() keeps the field off their cells.
  if ( auto item_sm = m_item_sm.lock() )
  {
    for ( auto item_entt : item_sm->at( pos ) )
    {
      if ( not reg().valid( item_entt ) or not reg().template all_of<Cmp::WorldItem>( item_entt ) ) continue;
      get_systems_event_queue().trigger( Events::DestroyItemEvent( item_entt ) );
    }
  }
}

//! @copydoc HazardFieldSystem::holds_protected_item()
template <ValidHazard HazardType>
bool HazardFieldSystem<HazardType>::holds_protected_item( const Cmp::Position &pos )
{
  const auto item_sm = m_item_sm.lock();
  if ( not item_sm ) return false;
  return std::ranges::any_of( item_sm->at( pos ), [&]( entt::entity item_entt )
  {
    if ( not reg().valid( item_entt ) ) return false;
    const auto *item_cmp = reg().template try_get<Cmp::WorldItem>( item_entt );
    return item_cmp and ( item_cmp->item_type == "item.cryptkey" or item_cmp->item_type.str().starts_with( "item.preservedjar" ) );
  } );
}

//! @copydoc HazardFieldSystem::holds_chest()
template <ValidHazard HazardType>
bool HazardFieldSystem<HazardType>::holds_chest( const Cmp::Position &pos ) const
{
  for ( auto [chest_entt, chest_cmp, chest_pos] : reg().template view<Cmp::Crypt::Chest, Cmp::Position>().each() )
  {
    if ( pos.findIntersection( chest_pos ) ) return true;
  }
  return false;
}

//! @copydoc HazardFieldSystem::in_protected_area()
template <ValidHazard HazardType>
bool HazardFieldSystem<HazardType>::in_protected_area( const Cmp::Position &pos ) const
{
  return std::ranges::any_of( m_protected_areas, [&]( const sf::FloatRect &area ) { return area.findIntersection( pos ).has_value(); } );
}

//! @copydoc HazardFieldSystem::rebuild_field_sm()
template <ValidHazard HazardType>
void HazardFieldSystem<HazardType>::rebuild_field_sm()
{
  m_field_sm.clear();
  for ( auto [entity, hazard_cmp, pos_cmp] : reg().template view<HazardType, Cmp::Position>().each() )
  {
    m_field_sm.insert( entity, pos_cmp );
  }
}

//! @copydoc HazardFieldSystem::update_hazard_field()
template <ValidHazard HazardType>
std::vector<sf::Vector2f> HazardFieldSystem<HazardType>::update_hazard_field( sf::Time dt )
{
  m_spread_update_timer += dt;
  const float spread_period_secs = m_scene == Cmp::SceneSettings::SceneId::CRYPT
                                       ? Sys::PersistSystem::get<typename Traits::CryptSpreadPeriodType>( reg() ).get_value()
                                       : Sys::PersistSystem::get<typename Traits::SpreadPeriodType>( reg() ).get_value();
  const sf::Time spread_period = sf::seconds( spread_period_secs );
  if ( m_spread_update_timer < spread_period ) return {};
  m_spread_update_timer = sf::Time::Zero;

  warn_orphaned_cells();

  // each field grows on its own: one field's cells can't use up another field's turn
  std::vector<sf::Vector2f> new_cell_positions;
  for ( auto field_entt : reg().template view<typename Traits::FieldType>() )
  {
    if ( auto new_cell_pos = spread_field( field_entt ) ) { new_cell_positions.push_back( *new_cell_pos ); }
  }
  return new_cell_positions;
}

//! @copydoc HazardFieldSystem::spread_field()
template <ValidHazard HazardType>
std::optional<sf::Vector2f> HazardFieldSystem<HazardType>::spread_field( entt::entity field_entt )
{
  auto reserved_sm = m_reserved_sm.lock();
  auto world_tile_sm = m_world_tile_sm.lock();
  auto hazard_view = reg().template view<HazardType, Cmp::Position>();
  auto candidate_view = this->candidate_view();

  Cmp::RandomInt hazard_spread_picker( 0, Traits::odds ); // 1-in-(odds + 1) chance per eligible adjacent cell

  // reused per hazard cell: the 3x3 neighbourhood from the world-tile / field grids
  std::vector<entt::entity> nearby_entts;

  for ( auto [hazard_entity, hazard_cmp, position_cmp] : hazard_view.each() )
  {
    SPDLOG_DEBUG( "Hazard {} active: {}", static_cast<uint32_t>( hazard_entity ), hazard_cmp.active );
    if ( not hazard_cmp.active or hazard_cmp.field != field_entt ) continue;

    // make the hazard field hitbox slightly larger to find adjacent obstacles
    auto hazard_hitbox = sf::FloatRect( position_cmp.position - Constants::kGridSizePxF, Constants::kGridSizePxF * 3.f );
    int adjacent_hazard_fields = 0;

    // Roll for one candidate; returns true if it was promoted to a new hazard cell.
    const auto try_spread_to = [&]( entt::entity candidate_entity, const Cmp::Position &candidate_pos_cmp ) -> bool
    {
      if ( not hazard_hitbox.findIntersection( candidate_pos_cmp ) ) return false;
      if ( reserved_sm and not reserved_sm->at( candidate_pos_cmp ).empty() ) return false;
      if ( holds_protected_item( candidate_pos_cmp ) or in_protected_area( candidate_pos_cmp ) or holds_chest( candidate_pos_cmp ) ) return false;
      if ( not is_candidate( candidate_entity ) ) return false;
      SPDLOG_DEBUG( "Hazard candidate cell {}", static_cast<uint32_t>( candidate_entity ) );

      auto hazard_pick = hazard_spread_picker.gen();
      SPDLOG_DEBUG( "hazard_pick:{}", hazard_pick );
      return hazard_pick == 0;
    };

    // add new hazard cell
    if ( world_tile_sm )
    {
      // only the 3x3 cells around this hazard cell, shuffled so no direction is favoured by bucket order
      nearby_entts = world_tile_sm->neighbours( position_cmp );
      std::ranges::shuffle( nearby_entts, hazard_spread_picker );
      for ( auto candidate_entity : nearby_entts )
      {
        if ( not in_candidate_view( candidate_entity ) ) continue;
        // copy: promote_to_hazard_cell() can swap-and-pop the Cmp::Position storage (see its doc)
        const Cmp::Position candidate_pos_cmp = reg().template get<Cmp::Position>( candidate_entity );
        if ( not try_spread_to( candidate_entity, candidate_pos_cmp ) ) continue;
        promote_to_hazard_cell( candidate_entity, candidate_pos_cmp, reserved_sm, field_entt );
        SPDLOG_DEBUG( "New hazard field created at entity {}", static_cast<uint32_t>( candidate_entity ) );
        return candidate_pos_cmp.position; // only add one cell per field per update period
      }
    }
    else
    {
      for ( auto candidate_entity : candidate_view )
      {
        const auto &candidate_pos_cmp = candidate_view.template get<Cmp::Position>( candidate_entity );
        if ( not try_spread_to( candidate_entity, candidate_pos_cmp ) ) continue;
        // copy: promote_to_hazard_cell() can swap-and-pop the Cmp::Position storage (see its doc)
        const Cmp::Position new_cell_pos = candidate_pos_cmp;
        promote_to_hazard_cell( candidate_entity, new_cell_pos, reserved_sm, field_entt );
        SPDLOG_DEBUG( "New hazard field created at entity {}", static_cast<uint32_t>( candidate_entity ) );
        return new_cell_pos.position; // only add one cell per field per update period
      }
    }

    // update adjacent hazard cell count from this system's own hazard-cell grid (3x3 around this cell),
    // instead of comparing against every hazard cell. De-duplicate in case an entity was inserted twice.
    nearby_entts = m_field_sm.neighbours( position_cmp );
    std::ranges::sort( nearby_entts );
    const auto duplicates = std::ranges::unique( nearby_entts );
    nearby_entts.erase( duplicates.begin(), duplicates.end() );
    for ( auto adj_hazard_entity : nearby_entts )
    {
      if ( hazard_entity == adj_hazard_entity or not reg().valid( adj_hazard_entity ) ) continue;
      if ( not reg().template all_of<HazardType>( adj_hazard_entity ) ) continue;
      const auto *adj_pos_cmp = reg().template try_get<Cmp::Position>( adj_hazard_entity );
      if ( adj_pos_cmp and hazard_hitbox.findIntersection( *adj_pos_cmp ) ) { adjacent_hazard_fields++; }
    }

    // if the hazard field is surrounded by hazard fields, then we can exclude it from future
    // searches
    SPDLOG_DEBUG( "Hazard {} adjacent count: {}", static_cast<uint32_t>( hazard_entity ), adjacent_hazard_fields );
    if ( adjacent_hazard_fields >= 4 ) { hazard_cmp.active = false; }
  }
  return std::nullopt;
}

//! @copydoc HazardFieldSystem::warn_orphaned_cells()
template <ValidHazard HazardType>
void HazardFieldSystem<HazardType>::warn_orphaned_cells()
{
  if ( m_warned_orphans ) return;
  for ( auto [hazard_entity, hazard_cmp] : reg().template view<HazardType>().each() )
  {
    if ( reg().valid( hazard_cmp.field ) and reg().template all_of<typename Traits::FieldType>( hazard_cmp.field ) ) continue;
    SPDLOG_WARN( "{} cell {} has no field entity: it will never spread", std::string( Traits::sprite_type ),
                 static_cast<uint32_t>( hazard_entity ) );
    m_warned_orphans = true;
    return;
  }
}

//! @copydoc HazardFieldSystem::check_player_hazard_field_collision()
template <ValidHazard HazardType>
void HazardFieldSystem<HazardType>::check_player_hazard_field_collision()
{
  auto hazard_view = reg().template view<HazardType, Cmp::Position>();
  auto player_view = reg().template view<Cmp::Player::Character, Cmp::PlayerStats, Cmp::Player::Mortality, const Cmp::Position>();
  const auto view_bounds = Utils::calculate_view_bounds( RenderSystem::get_world_view() );

  for ( auto [pc_entt, player_cmp, player_stats_cmp, player_mort_cmp, player_pos_cmp] : player_view.each() )
  {
    if ( not Utils::is_visible_in_view( view_bounds, player_pos_cmp ) ) continue;

    // dont spam death events if the player is already dead
    if ( player_mort_cmp.state == Cmp::Player::Mortality::State::DEAD ) continue;

    before_player_contact_check( pc_entt );

    // flying over hazards - no falling/decay/damage
    if ( Utils::Player::is_flying( reg() ) ) continue;

    for ( auto [hazard_entt, hazard_cmp, hazard_pos_cmp] : hazard_view.each() )
    {
      if ( on_player_contact( pc_entt, player_stats_cmp, player_pos_cmp, hazard_entt, hazard_pos_cmp ) ) return;
    }
  }
}

//! @brief Default hook: nothing to do before the player is checked against the field.
template <ValidHazard HazardType>
void HazardFieldSystem<HazardType>::before_player_contact_check( [[maybe_unused]] entt::entity pc_entt )
{
}

//! @brief Default hook: nothing to do when a new hazard cell is added.
template <ValidHazard HazardType>
void HazardFieldSystem<HazardType>::on_cell_promoted( [[maybe_unused]] entt::entity entity, [[maybe_unused]] const Cmp::Position &pos )
{
}

//! @brief No default: every hazard type must specialise this hook in its own .cpp.
template <ValidHazard HazardType>
bool HazardFieldSystem<HazardType>::on_player_contact( [[maybe_unused]] entt::entity pc_entt, [[maybe_unused]] Cmp::PlayerStats &player_stats,
                                                       [[maybe_unused]] const Cmp::Position &player_pos, [[maybe_unused]] entt::entity hazard_entt,
                                                       [[maybe_unused]] const Cmp::Position &hazard_pos )
{
  static_assert( false, "specialise HazardFieldSystem<HazardType>::on_player_contact for this hazard" );
  return false;
}

// Every hazard type is instantiated here. The concrete headers included above declare each type's hook
// specialisations, which must be visible before the instantiation. To add a hazard type, include its header above and
// add its line below.
template class HazardFieldSystem<Cmp::SinkholeCell>;
template class HazardFieldSystem<Cmp::CorruptionCell>;

} // namespace Game::Sys
