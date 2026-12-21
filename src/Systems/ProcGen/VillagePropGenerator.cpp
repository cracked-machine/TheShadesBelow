#include <Components/AnimData.hpp>
#include <Components/LootContainer.hpp>
#include <Components/Npc/NoPathFinding.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Obstacle.hpp>
#include <Components/Particle/BlockParticle.hpp>
#include <Components/Persistent/VillageExteriorPropChance.hpp>
#include <Components/Persistent/VillageFenceLineCount.hpp>
#include <Components/Persistent/VillagePotChance.hpp>
#include <Components/Persistent/VillageStorageChance.hpp>
#include <Components/Persistent/VillageWallItemChance.hpp>
#include <Components/Player/NoPath.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/SceneSettings/PlayerStartPosition.hpp>
#include <Components/Village/Building.hpp>
#include <Components/Village/Fireplace.hpp>
#include <Components/Village/Furniture.hpp>
#include <Components/Village/Path.hpp>
#include <Components/Village/PropMultiBlock.hpp>
#include <Components/Village/PropSegment.hpp>
#include <Components/Village/Storage.hpp>
#include <Components/Wall.hpp>
#include <Components/WorldTile.hpp>
#include <Components/ZOrderValue.hpp>
#include <Factory/LootFactory.hpp>
#include <Factory/MultiblockFactory.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/ProcGen/VillagePropGenerator.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Utils.hpp>

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <optional>
#include <vector>

namespace Game::Sys::ProcGen
{

namespace
{

constexpr std::array<sf::Vector2i, 4> kCardinals{ sf::Vector2i{ 1, 0 }, sf::Vector2i{ -1, 0 }, sf::Vector2i{ 0, 1 }, sf::Vector2i{ 0, -1 } };

constexpr std::array<const char *, 3> kExteriorSprites{ "sprite.village.exterior.barrels", "sprite.village.exterior.haybales",
                                                         "sprite.village.exterior.crates" };
constexpr std::array<const char *, 3> kRugSprites{ "sprite.village.interior.rug.blue", "sprite.village.interior.rug.green",
                                                    "sprite.village.interior.rug.red" };
constexpr const char *kFenceSprite{ "sprite.village.wall.ext" };
//! @brief "sprite.village.wall.ext" is a 3x3 fence frame; each tile has a post in its centre and rails to its edges.
//! Horizontal lines use the bottom row (rail to the right, both sides, to the left), vertical lines the left side.
constexpr std::size_t kFenceHorizontalStart{ 6 };
constexpr std::size_t kFenceHorizontalMiddle{ 7 };
constexpr std::size_t kFenceHorizontalEnd{ 8 };
constexpr std::size_t kFenceVertical{ 3 };
constexpr const char *kTableSprite{ "sprite.village.interior.table" };
constexpr const char *kFireplaceSprite{ "sprite.village.interior.fireplace" };
constexpr const char *kStorageSprite{ "sprite.village.interior.storage" };
constexpr const char *kFurnitureSprite{ "sprite.village.interior.furniture" };
constexpr const char *kPotSprite{ "sprite.village.interior.pot" };

//! @brief What occupies an interior cell while a building is being furnished.
enum class Occ : unsigned char { FREE, WALKABLE, BLOCKED };

//! @brief A map-sized (or interior-sized) grid of values, indexed by cell.
template <typename T>
class CellGrid
{
public:
  CellGrid( sf::Vector2i size, T fill )
      : m_size( size ),
        m_cells( static_cast<std::size_t>( size.x * size.y ), fill )
  {
  }
  [[nodiscard]] bool contains( sf::Vector2i c ) const { return c.x >= 0 and c.y >= 0 and c.x < m_size.x and c.y < m_size.y; }
  [[nodiscard]] T get( sf::Vector2i c ) const { return m_cells[index( c )]; }
  void set( sf::Vector2i c, T v ) { m_cells[index( c )] = v; }
  //! @brief Set every in-bounds cell of `rect`.
  void fill( const sf::IntRect &rect, T v )
  {
    for ( int y = rect.position.y; y < rect.position.y + rect.size.y; ++y )
    {
      for ( int x = rect.position.x; x < rect.position.x + rect.size.x; ++x )
      {
        if ( contains( { x, y } ) ) set( { x, y }, v );
      }
    }
  }
  [[nodiscard]] sf::Vector2i size() const { return m_size; }

private:
  [[nodiscard]] std::size_t index( sf::Vector2i c ) const { return static_cast<std::size_t>( c.y * m_size.x + c.x ); }
  sf::Vector2i m_size;
  std::vector<T> m_cells;
};

//! @brief `rect` grown by `margin` cells on every side.
sf::IntRect grow( const sf::IntRect &rect, int margin )
{
  return { rect.position - sf::Vector2i{ margin, margin }, rect.size + sf::Vector2i{ 2 * margin, 2 * margin } };
}

//! @brief Roll a percent chance.
bool roll_percent( Cmp::RandomInt &rng, int percent ) { return rng.gen() <= percent; }

} // namespace

void VillagePropGenerator::init( const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &item_sm,
                                 const PathFinding::SpatialHashGridSharedPtr &world_tile_sm )
{
  m_reserved_sm = reserved_sm;
  m_item_sm = item_sm;
  m_world_tile_sm = world_tile_sm;
}

void VillagePropGenerator::furnish_buildings()
{
  // copy the buildings out first: furnishing creates entities
  std::vector<Cmp::Village::Building> buildings;
  for ( const auto &[building_entt, building_cmp] : reg().view<Cmp::Village::Building>().each() )
  {
    buildings.push_back( building_cmp );
  }
  for ( const auto &building : buildings )
  {
    furnish( building );
  }
  SPDLOG_INFO( "Furnished {} village buildings: {} storage items, {} pots, {} furniture items", buildings.size(),
               reg().view<Cmp::Village::Storage>().size(),
               reg().view<Cmp::LootContainer>( entt::exclude<Cmp::Village::Storage> ).size_hint(), reg().view<Cmp::Village::Furniture>().size() );
}

void VillagePropGenerator::furnish( const Cmp::Village::Building &building )
{
  const sf::IntRect interior = building.interior_cells();
  const sf::Vector2i size = interior.size;
  CellGrid<Occ> occ( size, Occ::FREE );
  CellGrid<bool> keep_free( size, false );
  Cmp::RandomInt percent_rng{ 1, 100 };

  // the cells just inside each doorway, and their neighbours along the wall, stay clear. Local interior coordinates.
  std::vector<sf::Vector2i> entry_cells;
  for ( const sf::Vector2f doorway_px : building.m_doorways )
  {
    const sf::Vector2i door = Utils::Grid::px_to_cell( doorway_px ) - interior.position;
    const sf::Vector2i inner{ std::clamp( door.x, 0, size.x - 1 ), std::clamp( door.y, 0, size.y - 1 ) };
    entry_cells.push_back( inner );
    const bool vertical_wall = door.x < 0 or door.x >= size.x;
    const sf::Vector2i along = vertical_wall ? sf::Vector2i{ 0, 1 } : sf::Vector2i{ 1, 0 };
    for ( const sf::Vector2i c : { inner, inner + along, inner - along } )
    {
      if ( keep_free.contains( c ) ) keep_free.set( c, true );
    }
  }

  // centre pieces, nearest the centre first, each a cell clear of the others. Rugs are walkable.
  struct Piece
  {
    const Sprites::SpriteSheet *ss;
    Occ occ;
    bool is_fireplace;
  };
  Cmp::RandomInt rug_rng{ 0, static_cast<int>( kRugSprites.size() ) - 1 };
  const std::array<Piece, 3> pieces{ Piece{ &Sys::SpriteStore::instance().get( kTableSprite ), Occ::BLOCKED, false },
                                     Piece{ &Sys::SpriteStore::instance().get( kFireplaceSprite ), Occ::BLOCKED, true },
                                     Piece{ &Sys::SpriteStore::instance().get( kRugSprites.at( static_cast<std::size_t>( rug_rng.gen() ) ) ),
                                            Occ::WALKABLE, false } };
  struct Placed
  {
    const Piece *piece;
    sf::Vector2i cell;
  };
  std::vector<Placed> placed;
  // doubled coordinates, so half-cell centres stay integral
  const sf::Vector2i centre2 = size;
  for ( const auto &piece : pieces )
  {
    const sf::Vector2i fp = piece.ss->get_grid_size();
    std::vector<sf::Vector2i> best;
    int best_dist = std::numeric_limits<int>::max();
    for ( int y = kCentreInset; y + fp.y <= size.y - kCentreInset; ++y )
    {
      for ( int x = kCentreInset; x + fp.x <= size.x - kCentreInset; ++x )
      {
        bool clear = true;
        const sf::IntRect spaced = grow( { { x, y }, fp }, 1 );
        for ( int cy = spaced.position.y; clear and cy < spaced.position.y + spaced.size.y; ++cy )
        {
          for ( int cx = spaced.position.x; clear and cx < spaced.position.x + spaced.size.x; ++cx )
          {
            if ( occ.contains( { cx, cy } ) and occ.get( { cx, cy } ) != Occ::FREE ) clear = false;
          }
        }
        if ( not clear ) continue;
        const sf::Vector2i d = sf::Vector2i{ 2 * x + fp.x, 2 * y + fp.y } - centre2;
        const int dist = d.x * d.x + d.y * d.y;
        if ( dist < best_dist )
        {
          best_dist = dist;
          best.clear();
        }
        if ( dist == best_dist ) best.emplace_back( x, y );
      }
    }
    if ( best.empty() ) continue;
    const sf::Vector2i cell = best.at( static_cast<std::size_t>( Cmp::RandomInt{ 0, static_cast<int>( best.size() ) - 1 }.gen() ) );
    occ.fill( { cell, fp }, piece.occ );
    placed.push_back( { &piece, cell } );
  }

  // every walkable cell reaches a doorway, and every blocked cell has a walkable neighbour to be faced from
  auto layout_ok = [&]()
  {
    CellGrid<bool> seen( size, false );
    std::vector<sf::Vector2i> stack;
    for ( const auto c : entry_cells )
    {
      if ( occ.get( c ) == Occ::BLOCKED or seen.get( c ) ) continue;
      seen.set( c, true );
      stack.push_back( c );
    }
    while ( not stack.empty() )
    {
      const sf::Vector2i c = stack.back();
      stack.pop_back();
      for ( const auto offset : kCardinals )
      {
        const sf::Vector2i n = c + offset;
        if ( not occ.contains( n ) or seen.get( n ) or occ.get( n ) == Occ::BLOCKED ) continue;
        seen.set( n, true );
        stack.push_back( n );
      }
    }
    for ( int y = 0; y < size.y; ++y )
    {
      for ( int x = 0; x < size.x; ++x )
      {
        const sf::Vector2i c{ x, y };
        if ( occ.get( c ) != Occ::BLOCKED )
        {
          if ( not seen.get( c ) ) return false;
          continue;
        }
        if ( std::ranges::none_of( kCardinals, [&]( sf::Vector2i o ) { return occ.contains( c + o ) and occ.get( c + o ) != Occ::BLOCKED; } ) )
        {
          return false;
        }
      }
    }
    return true;
  };

  // wall items (storage, pots or furniture) along the inner walls, a cell clear of the centre pieces
  std::vector<sf::Vector2i> candidates;
  for ( int y = 0; y < size.y; ++y )
  {
    for ( int x = 0; x < size.x; ++x )
    {
      const sf::Vector2i c{ x, y };
      const bool edge = x == 0 or y == 0 or x == size.x - 1 or y == size.y - 1;
      if ( not edge or keep_free.get( c ) ) continue;
      bool near_piece = false;
      for ( const auto &p : placed )
      {
        if ( grow( { p.cell, p.piece->ss->get_grid_size() }, 1 ).contains( c ) ) near_piece = true;
      }
      if ( not near_piece ) candidates.push_back( c );
    }
  }
  Cmp::RandomInt shuffle_rng{ 0, 1 };
  std::ranges::shuffle( candidates, shuffle_rng );
  const int wall_item_chance = Sys::PersistSystem::get<Cmp::Persist::VillageWallItemChance>( reg() ).get_value();
  std::vector<sf::Vector2i> wall_item_cells;
  for ( const auto c : candidates )
  {
    if ( not roll_percent( percent_rng, wall_item_chance ) ) continue;
    occ.set( c, Occ::BLOCKED );
    if ( layout_ok() ) { wall_item_cells.push_back( c ); }
    else { occ.set( c, Occ::FREE ); }
  }

  // the layout is settled: create the entities
  for ( const auto &p : placed )
  {
    const sf::Vector2i cell = interior.position + p.cell;
    if ( p.piece->is_fireplace ) { reg().emplace<Cmp::Village::Fireplace>( add_blocking_item( cell, *p.piece->ss, 0, true ) ); }
    else { add_prop( cell, *p.piece->ss, true ); }
  }
  // storage always holds gold, pots drop health/repair when smashed, furniture never holds anything
  const Sprites::SpriteSheet &ss_storage = Sys::SpriteStore::instance().get( kStorageSprite );
  const Sprites::SpriteSheet &ss_pot = Sys::SpriteStore::instance().get( kPotSprite );
  const Sprites::SpriteSheet &ss_furniture = Sys::SpriteStore::instance().get( kFurnitureSprite );
  const int storage_chance = Sys::PersistSystem::get<Cmp::Persist::VillageStorageChance>( reg() ).get_value();
  const int pot_chance = Sys::PersistSystem::get<Cmp::Persist::VillagePotChance>( reg() ).get_value();
  for ( const auto c : wall_item_cells )
  {
    const sf::Vector2i cell = interior.position + c;
    const int roll = percent_rng.gen();
    if ( roll <= storage_chance )
    {
      add_storage( cell, ss_storage );
    }
    else if ( roll <= storage_chance + pot_chance ) { add_pot( cell, ss_pot ); }
    else { reg().emplace<Cmp::Village::Furniture>( add_blocking_item( cell, ss_furniture, ss_furniture.get_random_texture_index(), false ) ); }
  }
}

void VillagePropGenerator::scatter_exterior( sf::Vector2u map_grid_size )
{
  const sf::Vector2i map_size{ static_cast<int>( map_grid_size.x ), static_cast<int>( map_grid_size.y ) };
  CellGrid<bool> blocked( map_size, false );

  for ( const auto &[path_entt, pos_cmp] : reg().view<Cmp::Village::Path, Cmp::Position>().each() )
  {
    blocked.fill( grow( { Utils::Grid::px_to_cell( pos_cmp.position ), { 1, 1 } }, kPathMargin ), true );
  }
  for ( const auto &[building_entt, building_cmp] : reg().view<Cmp::Village::Building>().each() )
  {
    blocked.fill( grow( building_cmp.footprint_cells(), kBuildingMargin ), true );
  }
  const sf::Vector2f start_px = Utils::scene_setting<Cmp::SceneSettings::PlayerStartPosition>( reg() ).position;
  blocked.fill( grow( { Utils::Grid::px_to_cell( start_px ), { 1, 1 } }, kSpawnMargin ), true );
  for ( const auto &[npc_entt, npc_cmp, pos_cmp] : reg().view<Cmp::Npc::NPC, Cmp::Position>().each() )
  {
    blocked.fill( grow( { Utils::Grid::px_to_cell( pos_cmp.position ), { 1, 1 } }, kSpawnMargin ), true );
  }

  // structures, items, obstacles, and cells with no world tile to build a segment from
  const auto reserved_sm = m_reserved_sm.lock();
  const auto item_sm = m_item_sm.lock();
  const auto world_tile_sm = m_world_tile_sm.lock();
  for ( int cy = 0; cy < map_size.y; ++cy )
  {
    for ( int cx = 0; cx < map_size.x; ++cx )
    {
      const sf::Vector2i cell{ cx, cy };
      if ( blocked.get( cell ) ) continue;
      const Cmp::Position pos( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF );
      bool is_blocked = ( reserved_sm and not reserved_sm->at( pos ).empty() ) or ( item_sm and not item_sm->at( pos ).empty() );
      if ( not is_blocked and world_tile_sm )
      {
        bool has_tile = false;
        for ( auto e : world_tile_sm->at( pos ) )
        {
          if ( not reg().valid( e ) or not reg().all_of<Cmp::WorldTile>( e ) ) continue;
          has_tile = true;
          if ( reg().any_of<Cmp::Obstacle, Cmp::Wall, Cmp::Player::NoPath, Cmp::Npc::NoPathFinding>( e ) ) is_blocked = true;
        }
        if ( not has_tile ) is_blocked = true;
      }
      if ( is_blocked ) blocked.set( cell, true );
    }
  }

  // fences and props: each clear of blocked cells and of the others' one-cell surround, so nothing gets walled in
  CellGrid<bool> prop_zone( map_size, false );
  auto is_clear = [&]( const sf::IntRect &rect )
  {
    for ( int cy = rect.position.y; cy < rect.position.y + rect.size.y; ++cy )
    {
      for ( int cx = rect.position.x; cx < rect.position.x + rect.size.x; ++cx )
      {
        const sf::Vector2i c{ cx, cy };
        if ( not blocked.contains( c ) or blocked.get( c ) or prop_zone.get( c ) ) return false;
      }
    }
    return true;
  };

  // straight fence lines first, so the props fill in around them
  const int fence_target = Sys::PersistSystem::get<Cmp::Persist::VillageFenceLineCount>( reg() ).get_value();
  const Sprites::SpriteSheet &ss_fence = Sys::SpriteStore::instance().get( kFenceSprite );
  Cmp::RandomInt x_rng{ 0, std::max( 0, map_size.x - 1 ) };
  Cmp::RandomInt y_rng{ 0, std::max( 0, map_size.y - 1 ) };
  Cmp::RandomInt length_rng{ kFenceMinLength, kFenceMaxLength };
  Cmp::RandomInt orientation_rng{ 0, 1 };
  int fence_count = 0;
  for ( int attempt = 0; fence_count < fence_target and attempt < fence_target * kFenceAttemptsPerLine; ++attempt )
  {
    const sf::Vector2i start{ x_rng.gen(), y_rng.gen() };
    const int length = length_rng.gen();
    const bool horizontal = orientation_rng.gen() == 0;
    const sf::IntRect line{ start, horizontal ? sf::Vector2i{ length, 1 } : sf::Vector2i{ 1, length } };
    if ( not is_clear( line ) ) continue;
    prop_zone.fill( grow( line, 1 ), true );
    for ( int i = 0; i < length; ++i )
    {
      std::size_t sprite_index = kFenceVertical;
      if ( horizontal ) { sprite_index = i == 0 ? kFenceHorizontalStart : ( i == length - 1 ? kFenceHorizontalEnd : kFenceHorizontalMiddle ); }
      add_fence( start + ( horizontal ? sf::Vector2i{ i, 0 } : sf::Vector2i{ 0, i } ), ss_fence, sprite_index );
    }
    ++fence_count;
  }

  std::vector<sf::Vector2i> cells;
  cells.reserve( static_cast<std::size_t>( map_size.x * map_size.y ) );
  for ( int cy = 0; cy + 1 < map_size.y; ++cy )
  {
    for ( int cx = 0; cx + 1 < map_size.x; ++cx )
    {
      cells.emplace_back( cx, cy );
    }
  }
  Cmp::RandomInt shuffle_rng{ 0, 1 };
  std::ranges::shuffle( cells, shuffle_rng );

  const int chance = Sys::PersistSystem::get<Cmp::Persist::VillageExteriorPropChance>( reg() ).get_value();
  Cmp::RandomInt percent_rng{ 1, 100 };
  Cmp::RandomInt sprite_rng{ 0, static_cast<int>( kExteriorSprites.size() ) - 1 };
  int count = 0;
  for ( const auto top_left : cells )
  {
    const Sprites::SpriteSheet &ss = Sys::SpriteStore::instance().get( kExteriorSprites.at( static_cast<std::size_t>( sprite_rng.gen() ) ) );
    const sf::IntRect footprint{ top_left, ss.get_grid_size() };
    if ( not is_clear( footprint ) or not roll_percent( percent_rng, chance ) ) continue;
    prop_zone.fill( grow( footprint, 1 ), true );
    add_prop( top_left, ss, false );
    ++count;
  }
  SPDLOG_INFO( "Scattered {} village fence lines and {} exterior props", fence_count, count );
}

void VillagePropGenerator::add_prop( sf::Vector2i cell, const Sprites::SpriteSheet &ss, bool interior )
{
  const auto reserved_sm = m_reserved_sm.lock();
  const auto world_tile_sm = m_world_tile_sm.lock();
  const sf::Vector2i fp = ss.get_grid_size();
  for ( int dy = 0; dy < fp.y; ++dy )
  {
    for ( int dx = 0; dx < fp.x; ++dx )
    {
      world_tile_at( cell + sf::Vector2i{ dx, dy } );
    }
  }
  // the floor already reserves interior cells, which would make the factory skip them: reserve them ourselves
  auto *factory_reserved_sm = interior ? nullptr : reserved_sm.get();
  const auto [prop_entt, segment_entts] = Factory::Multiblock::add_multiblock_with_segments<Cmp::Village::PropMultiBlock, Cmp::Village::PropSegment>(
      reg(), Utils::Grid::cell_to_px( cell ), ss, 0, 0, factory_reserved_sm, world_tile_sm.get() );
  if ( interior and reserved_sm )
  {
    for ( auto segment_entt : segment_entts )
    {
      reserved_sm->insert( segment_entt, reg().get<Cmp::Position>( segment_entt ) );
    }
  }
}

entt::entity VillagePropGenerator::add_blocking_item( sf::Vector2i cell, const Sprites::SpriteSheet &ss, std::size_t variant, bool animated )
{
  const Cmp::Position pos_cmp( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF );
  const auto entt = reg().create();
  reg().emplace<Cmp::Position>( entt, pos_cmp );
  // clang-format off
  reg().emplace<Cmp::AnimData>( entt, Cmp::AnimData::Config{
        .sprite_type = ss.type(),
        .frame_index_offset = variant,
        .enabled = animated,
        .anim_type = Cmp::AnimType::LOOP
  });
  // clang-format on
  reg().emplace<Cmp::ZOrderValue>( entt, ss.zorder( 0, pos_cmp.position.y ) );
  reg().emplace<Cmp::Player::NoPath>( entt );
  reg().emplace<Cmp::Npc::NoPathFinding>( entt );
  reg().emplace<Cmp::Particle::BlockParticle>( entt );
  if ( const auto reserved_sm = m_reserved_sm.lock() ) { reserved_sm->insert( entt, pos_cmp ); }
  return entt;
}

void VillagePropGenerator::add_fence( sf::Vector2i cell, const Sprites::SpriteSheet &ss, std::size_t sprite_index )
{
  // a blocking obstacle, like the university sign
  const auto fence_entt = world_tile_at( cell );
  const Cmp::Position pos_cmp = reg().get<Cmp::Position>( fence_entt );
  Factory::Obstacle::add_obstacle( reg(), fence_entt );
  Factory::Obstacle::decorate_obstacle( reg(), fence_entt, pos_cmp, ss, sprite_index, ss.zorder( sprite_index, pos_cmp.y() ) );
  if ( const auto reserved_sm = m_reserved_sm.lock() ) { reserved_sm->insert( fence_entt, pos_cmp ); }
}

entt::entity VillagePropGenerator::add_loot_container( sf::Vector2i cell, const Sprites::SpriteSheet &ss )
{
  // smashed by the shovel (Sys::ActionSystem), arrows or bombs, which raise Events::DestroyLootContainerEvent.
  // Not reserved, so loot can drop on its cell; the floor under it already is.
  const Cmp::Position pos_cmp( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF );
  const auto entt = reg().create();
  reg().emplace<Cmp::Position>( entt, pos_cmp );
  Factory::Loot::create_loot_container( reg(), entt, pos_cmp, ss.type(), ss.get_random_texture_index(), 0.f );
  // the sheet's z-order, not create_loot_container()'s offset
  reg().emplace_or_replace<Cmp::ZOrderValue>( entt, ss.zorder( 0, pos_cmp.position.y ) );
  return entt;
}

void VillagePropGenerator::add_pot( sf::Vector2i cell, const Sprites::SpriteSheet &ss )
{
  // Sys::LootSystem breaks it and rolls its loot, as the graveyard pots
  add_loot_container( cell, ss );
}

void VillagePropGenerator::add_storage( sf::Vector2i cell, const Sprites::SpriteSheet &ss )
{
  // Sys::VillageStorageSystem opens it: E while facing it, or smashed like a pot
  reg().emplace<Cmp::Village::Storage>( add_loot_container( cell, ss ) );
}

entt::entity VillagePropGenerator::world_tile_at( sf::Vector2i cell )
{
  const Cmp::Position pos( Utils::Grid::cell_to_px( cell ), Constants::kGridSizePxF );
  const auto world_tile_sm = m_world_tile_sm.lock();
  if ( world_tile_sm )
  {
    for ( auto e : world_tile_sm->at( pos ) )
    {
      if ( reg().valid( e ) and reg().all_of<Cmp::WorldTile>( e ) ) return e;
    }
  }
  auto entt = Factory::Obstacle::create_world_pos( reg(), pos.position );
  if ( world_tile_sm ) world_tile_sm->insert( entt, pos );
  return entt;
}

} // namespace Game::Sys::ProcGen
