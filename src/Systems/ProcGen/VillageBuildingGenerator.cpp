#include <Components/Npc/Drknox.hpp>
#include <Components/Persistent/VillageBuildingClearance.hpp>
#include <Components/Persistent/VillageBuildingMaxArea.hpp>
#include <Components/Persistent/VillageBuildingMaxCount.hpp>
#include <Components/Persistent/VillageBuildingMinArea.hpp>
#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/SceneSettings/PlayerStartPosition.hpp>
#include <Components/Village/Building.hpp>
#include <Components/Village/UniversityEntrance.hpp>
#include <Components/Wall.hpp>
#include <Components/WorldTile.hpp>
#include <Factory/ObstacleFactory.hpp>
#include <Factory/WallFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/ProcGen/VillageBuildingGenerator.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Utils.hpp>

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <limits>
#include <optional>
#include <utility>

namespace Game::Sys::ProcGen
{

namespace
{

//! @brief A building side, for doorway placement.
enum class Side : int { NORTH = 0, EAST = 1, SOUTH = 2, WEST = 3 };

} // namespace

void VillageBuildingGenerator::init( const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &item_sm,
                                     const PathFinding::SpatialHashGridSharedPtr &world_tile_sm )
{
  m_reserved_sm = reserved_sm;
  m_item_sm = item_sm;
  m_world_tile_sm = world_tile_sm;
}

void VillageBuildingGenerator::generate( sf::Vector2u map_grid_size )
{
  const int max_count = Sys::PersistSystem::get<Cmp::Persist::VillageBuildingMaxCount>( reg() ).get_value();
  const int min_area = Sys::PersistSystem::get<Cmp::Persist::VillageBuildingMinArea>( reg() ).get_value();
  const int max_area = Sys::PersistSystem::get<Cmp::Persist::VillageBuildingMaxArea>( reg() ).get_value();
  // kept from other buildings and the scene's boundary walls, measured from each building's outermost cells
  // (its walls, and the cap row above its top wall)
  const int clearance = Sys::PersistSystem::get<Cmp::Persist::VillageBuildingClearance>( reg() ).get_value();
  const int map_w = static_cast<int>( map_grid_size.x );
  const int map_h = static_cast<int>( map_grid_size.y );

  // the cell the player spawns in on entering the village: keep it clear of buildings
  const sf::Vector2f start_px = Utils::scene_setting<Cmp::SceneSettings::PlayerStartPosition>( reg() ).position;
  const sf::Vector2i start_cell = Utils::Grid::px_to_cell( start_px );

  // every building placed so far; build() adds one entity per building
  const auto building_view = reg().view<Cmp::Village::Building>();
  int attempts = 0;
  while ( static_cast<int>( building_view.size() ) < max_count )
  {
    if ( attempts++ >= kMaxAttempts )
    {
      SPDLOG_WARN( "Max attempts reached when generating village buildings, placed {}/{}.", building_view.size(), max_count );
      break;
    }

    // interior size: min_area <= iw * ih <= max_area
    const int iw = Cmp::RandomInt{ kMinInteriorSide, std::max( kMinInteriorSide, max_area / kMinInteriorSide ) }.gen();
    const int ih_min = std::max( kMinInteriorSide, ( min_area + iw - 1 ) / iw );
    const int ih_max = max_area / iw;
    if ( ih_min > ih_max ) continue;
    const int ih = Cmp::RandomInt{ ih_min, ih_max }.gen();
    if ( std::max( iw, ih ) > kMaxInteriorSideRatio * std::min( iw, ih ) ) continue;

    // outline = interior + one-cell wall ring; row 0 is left free for the top-row caps.
    // The outline's top-left corner stays fixed at this position while the building shrinks below.
    if ( iw + 2 > map_w or ih + 3 > map_h ) continue;
    const sf::Vector2i origin{ Cmp::RandomInt{ 0, map_w - ( iw + 2 ) }.gen(), Cmp::RandomInt{ 1, map_h - ( ih + 2 ) }.gen() };

    // try the rolled size, then progressively smaller ones (one cell off the longer side first) down to the minimum
    // area, before abandoning this position
    sf::Vector2i interior{ iw, ih };
    bool fits = can_place( footprint_cells( origin, interior ), clearance, start_cell );
    while ( not fits )
    {
      const sf::Vector2i shrink_w{ interior.x - 1, interior.y };
      const sf::Vector2i shrink_h{ interior.x, interior.y - 1 };
      const std::array<sf::Vector2i, 2> candidates = interior.x >= interior.y ? std::array{ shrink_w, shrink_h } : std::array{ shrink_h, shrink_w };
      const auto next = std::ranges::find_if( candidates, [&]( sf::Vector2i c ) { return is_allowed_interior( c, min_area ); } );
      if ( next == candidates.end() ) break;
      interior = *next;
      fits = can_place( footprint_cells( origin, interior ), clearance, start_cell );
    }
    if ( not fits ) continue;

    SPDLOG_DEBUG( "Village building at ({}, {}) interior {}x{} ({} cells, rolled {}x{})", origin.x, origin.y, interior.x, interior.y,
                  interior.x * interior.y, iw, ih );
    build( sf::IntRect{ origin, { interior.x + 2, interior.y + 2 } } );
  }

  SPDLOG_INFO( "Generated {} village buildings in {} attempts", building_view.size(), attempts );
}

sf::IntRect VillageBuildingGenerator::footprint_cells( sf::Vector2i origin, sf::Vector2i interior )
{
  return { { origin.x, origin.y - 1 }, { interior.x + 2, interior.y + 3 } };
}

bool VillageBuildingGenerator::is_allowed_interior( sf::Vector2i interior, int min_area )
{
  return interior.x >= kMinInteriorSide and interior.y >= kMinInteriorSide and interior.x * interior.y >= min_area and
         std::max( interior.x, interior.y ) <= kMaxInteriorSideRatio * std::min( interior.x, interior.y );
}

bool VillageBuildingGenerator::can_place( const sf::IntRect &footprint, int clearance, sf::Vector2i start_cell ) const
{
  const sf::IntRect spaced{ footprint.position - sf::Vector2i{ clearance, clearance },
                            footprint.size + sf::Vector2i{ 2 * clearance, 2 * clearance } };
  if ( spaced.contains( start_cell ) ) return false;
  for ( const auto &[entt, other] : reg().view<Cmp::Village::Building>().each() )
  {
    if ( spaced.findIntersection( other.footprint_cells() ).has_value() ) return false;
  }
  if ( is_wall_within( spaced ) ) return false;
  return not is_area_blocked( footprint );
}

bool VillageBuildingGenerator::is_wall_within( const sf::IntRect &cells ) const
{
  const auto reserved_sm = m_reserved_sm.lock();
  if ( not reserved_sm ) return false;
  for ( int cy = cells.position.y; cy < cells.position.y + cells.size.y; ++cy )
  {
    for ( int cx = cells.position.x; cx < cells.position.x + cells.size.x; ++cx )
    {
      const Cmp::Position pos( Utils::Grid::cell_to_px( { cx, cy } ), Constants::kGridSizePxF );
      for ( auto e : reserved_sm->at( pos ) )
      {
        if ( reg().valid( e ) and reg().all_of<Cmp::Wall>( e ) ) return true;
      }
    }
  }
  return false;
}

bool VillageBuildingGenerator::is_area_blocked( const sf::IntRect &cells ) const
{
  const auto reserved_sm = m_reserved_sm.lock();
  const auto item_sm = m_item_sm.lock();
  for ( int cy = cells.position.y; cy < cells.position.y + cells.size.y; ++cy )
  {
    for ( int cx = cells.position.x; cx < cells.position.x + cells.size.x; ++cx )
    {
      const Cmp::Position pos( Utils::Grid::cell_to_px( { cx, cy } ), Constants::kGridSizePxF );
      if ( reserved_sm and not reserved_sm->at( pos ).empty() ) return true;
      if ( item_sm and not item_sm->at( pos ).empty() ) return true;
    }
  }
  return false;
}

void VillageBuildingGenerator::build( const sf::IntRect &outline )
{
  const Sprites::SpriteSheet &ss_main = Sys::SpriteStore::instance().get( "sprite.village.building.wall.main" );
  const Sprites::SpriteSheet &ss_cap = Sys::SpriteStore::instance().get( "sprite.village.building.wall.cap" );
  const auto reserved_sm = m_reserved_sm.lock();

  const int left = outline.position.x;
  const int top = outline.position.y;
  const int right = left + outline.size.x - 1;
  const int bottom = top + outline.size.y - 1;

  // 1 or 2 doorways, never two on the same side, each on a non-corner cell
  std::array<sf::Vector2i, 2> doors{};
  const int door_count = Cmp::RandomInt{ 1, 2 }.gen();
  const int first_side = Cmp::RandomInt{ 0, 3 }.gen();
  const std::array<int, 2> sides{ first_side, ( first_side + Cmp::RandomInt{ 1, 3 }.gen() ) % 4 };
  for ( int i = 0; i < door_count; ++i )
  {
    const int along_x = Cmp::RandomInt{ left + 1, right - 1 }.gen();
    const int along_y = Cmp::RandomInt{ top + 1, bottom - 1 }.gen();
    switch ( static_cast<Side>( sides.at( i ) ) )
    {
      case Side::NORTH: doors.at( i ) = { along_x, top }; break;
      case Side::EAST: doors.at( i ) = { right, along_y }; break;
      case Side::SOUTH: doors.at( i ) = { along_x, bottom }; break;
      case Side::WEST: doors.at( i ) = { left, along_y }; break;
    }
  }

  // one entity per building, recording its bounds, doorways and wall/cap entities
  std::vector<sf::Vector2f> doorways_px;
  doorways_px.reserve( door_count );
  for ( int i = 0; i < door_count; ++i )
  {
    doorways_px.push_back( Utils::Grid::cell_to_px( doors.at( i ) ) );
  }
  const sf::FloatRect outline_px = Utils::Grid::cell_to_px( outline );
  const auto building_entt = reg().create();
  auto &building_cmp = reg().emplace<Cmp::Village::Building>( building_entt, outline_px.position, outline_px.size, std::move( doorways_px ) );

  auto is_wall = [&]( sf::Vector2i cell )
  {
    if ( cell.x < left or cell.x > right or cell.y < top or cell.y > bottom ) return false;
    const bool on_perimeter = cell.x == left or cell.x == right or cell.y == top or cell.y == bottom;
    if ( not on_perimeter ) return false;
    for ( int i = 0; i < door_count; ++i )
    {
      if ( doors.at( i ) == cell ) return false;
    }
    return true;
  };

  for ( int cy = top; cy <= bottom; ++cy )
  {
    for ( int cx = left; cx <= right; ++cx )
    {
      const sf::Vector2i cell{ cx, cy };
      if ( not is_wall( cell ) ) continue;

      const auto [main_entt, cap_entt] = Factory::Obstacle::add_building_wall( reg(), reserved_sm.get(), world_tile_at( cell ), ss_main, ss_cap );
      building_cmp.m_wall_entities.push_back( main_entt );
      building_cmp.m_cap_entities.push_back( cap_entt );
    }
  }

  // interior floor: random variants of the path center tile
  const Sprites::SpriteSheet &ss_floor = Sys::SpriteStore::instance().get( "sprite.village.path.center" );
  Cmp::RandomInt floor_variant_rng{ 0, static_cast<int>( ss_floor.sheet_size() ) - 1 };
  for ( int cy = top + 1; cy < bottom; ++cy )
  {
    for ( int cx = left + 1; cx < right; ++cx )
    {
      const sf::Vector2f pos_px = Utils::Grid::cell_to_px( { cx, cy } );
      const auto floor_entt = Factory::Wall::add_path_entity( reg(), pos_px, ss_floor, static_cast<std::size_t>( floor_variant_rng.gen() ) );
      reg().emplace<Cmp::Village::Building::Floor>( floor_entt );
      if ( reserved_sm ) reserved_sm->insert( floor_entt, Cmp::Position( pos_px, Constants::kGridSizePxF ) );
      building_cmp.m_floor_entities.push_back( floor_entt );
    }
  }
}

void VillageBuildingGenerator::mark_university( sf::Vector2u map_grid_size )
{
  // the building reaching furthest to the right
  entt::entity university_entt = entt::null;
  float university_right = std::numeric_limits<float>::lowest();
  for ( const auto &[building_entt, building_cmp] : reg().view<Cmp::Village::Building>().each() )
  {
    const float right = building_cmp.position.x + building_cmp.size.x;
    if ( right <= university_right ) continue;
    university_right = right;
    university_entt = building_entt;
  }
  if ( university_entt == entt::null )
  {
    SPDLOG_WARN( "No village building to mark as the university" );
    return;
  }
  auto &building_cmp = reg().get<Cmp::Village::Building>( university_entt );

  // Dr Knox runs for the doorway nearest him; without him, the leftmost one (facing the rest of the village)
  std::optional<sf::Vector2f> knox_px;
  for ( const auto &[knox_entt, knox_cmp, knox_pos_cmp] : reg().view<Cmp::Npc::Drknox, Cmp::Position>().each() )
  {
    knox_px = knox_pos_cmp.position;
  }
  std::size_t doorway_index = 0;
  float best_score = std::numeric_limits<float>::max();
  for ( std::size_t i = 0; i < building_cmp.m_doorways.size(); ++i )
  {
    const sf::Vector2f doorway_px = building_cmp.m_doorways.at( i );
    const float score = knox_px ? ( doorway_px - *knox_px ).length() : doorway_px.x;
    if ( score >= best_score ) continue;
    best_score = score;
    doorway_index = i;
  }

  // which wall the doorway is in decides the way in, and where the sign goes: outside the wall, beside the doorway.
  // The cell straight out from the doorway is left clear for the pathway spur.
  const sf::Vector2i door = Utils::Grid::px_to_cell( building_cmp.m_doorways.at( doorway_index ) );
  const sf::IntRect outline = building_cmp.exterior_cells();
  const int left = outline.position.x;
  const int top = outline.position.y;
  const int right = left + outline.size.x - 1;
  const int bottom = top + outline.size.y - 1;
  sf::Vector2i inward;
  std::array<sf::Vector2i, 2> sign_cells{};
  if ( door.x == left )
  {
    inward = { 1, 0 };
    sign_cells = { sf::Vector2i{ left - 1, door.y - 1 }, sf::Vector2i{ left - 1, door.y + 1 } };
  }
  else if ( door.x == right )
  {
    inward = { -1, 0 };
    sign_cells = { sf::Vector2i{ right + 1, door.y - 1 }, sf::Vector2i{ right + 1, door.y + 1 } };
  }
  else if ( door.y == top )
  {
    // beyond the cap row above the top wall
    inward = { 0, 1 };
    sign_cells = { sf::Vector2i{ door.x - 1, top - 2 }, sf::Vector2i{ door.x + 1, top - 2 } };
  }
  else
  {
    inward = { 0, -1 };
    sign_cells = { sf::Vector2i{ door.x - 1, bottom + 1 }, sf::Vector2i{ door.x + 1, bottom + 1 } };
  }
  reg().emplace<Cmp::Village::UniversityEntrance>( university_entt, doorway_index, Utils::Grid::cell_to_px( door + inward ) );
  SPDLOG_INFO( "University building at ({}, {}), doorway ({}, {})", left, top, door.x, door.y );

  const sf::IntRect map_cells{ { 0, 0 }, { static_cast<int>( map_grid_size.x ), static_cast<int>( map_grid_size.y ) } };
  const std::optional<sf::Vector2i> knox_cell = knox_px ? std::optional{ Utils::Grid::px_to_cell( *knox_px ) } : std::nullopt;
  const auto sign_cell = std::ranges::find_if( sign_cells, [&]( sf::Vector2i cell )
  { return map_cells.contains( cell ) and cell != knox_cell and not is_area_blocked( sf::IntRect{ cell, { 1, 1 } } ); } );
  if ( sign_cell == sign_cells.end() )
  {
    SPDLOG_WARN( "No free cell for the university sign beside doorway ({}, {})", door.x, door.y );
    return;
  }

  // a blocking obstacle, like the building walls
  const Sprites::SpriteSheet &ss_sign = Sys::SpriteStore::instance().get( "sprite.village.university.sign.complete" );
  const auto sign_entt = world_tile_at( *sign_cell );
  const Cmp::Position sign_pos_cmp = reg().get<Cmp::Position>( sign_entt );
  Factory::Obstacle::add_obstacle( reg(), sign_entt );
  Factory::Obstacle::decorate_obstacle( reg(), sign_entt, sign_pos_cmp, ss_sign, 0, ss_sign.zorder( 0, sign_pos_cmp.y() ) );
  if ( const auto reserved_sm = m_reserved_sm.lock() ) { reserved_sm->insert( sign_entt, sign_pos_cmp ); }
}

entt::entity VillageBuildingGenerator::world_tile_at( sf::Vector2i cell )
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
