#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <Components/University/ObjectiveRoom.hpp>
#include <Components/University/Room.hpp>
#include <Components/University/UtilityRoom.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <SceneControl/SceneData.hpp>
#include <Sprites/FloorMesh.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/University.hpp>
#include <Utils/Utils.hpp>

#include <SFML/Graphics/RenderTarget.hpp>
#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <stdexcept>
#include <unordered_map>

namespace Game::Sprites
{

namespace
{
//! @brief Vertices per floor tile: two triangles.
constexpr std::size_t kVerticesPerTile = 6;
} // namespace

FloorMesh::FloorMesh( const PathFinding::SpatialHashGrid &void_sm, const Scene::SceneDataSharedPtr &scene_data, const Sys::SpriteKey &sheet_key )
    : m_sheet_key{ sheet_key }
{
  build( void_sm, scene_data, {}, {} );
}

FloorMesh::FloorMesh(
    const PathFinding::SpatialHashGrid &void_sm, const Scene::SceneDataSharedPtr &scene_data, const Sys::SpriteKey &sheet_key, FloorType type,
    const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm
)
    : m_sheet_key{ sheet_key }
{
  if ( type == FloorType::UniversityCorridor )
  {
    build( void_sm, scene_data, [&]( sf::Vector2i cell ) { return Utils::University::is_corridor_floor( reg, building_sm, cell ); }, {} );
    return;
  }
  if ( type == FloorType::UniversitySecretPassage )
  {
    build( void_sm, scene_data, [&]( sf::Vector2i cell ) { return Utils::University::is_secret_passage_floor( reg, building_sm, cell ); }, {} );
    return;
  }

  const bool utility = type == FloorType::UniversityUtilityRoom;
  auto gets_tile = [&]( sf::Vector2i cell ) -> bool
  {
    if ( Utils::University::is_corridor_floor( reg, building_sm, cell ) ) return false;
    const entt::entity structure = Utils::University::floor_structure_at( reg, building_sm, cell );
    return structure != entt::null and reg.any_of<Cmp::University::Room, Cmp::University::ObjectiveRoom>( structure ) and
           reg.all_of<Cmp::University::UtilityRoom>( structure ) == utility;
  };

  // each room is floored with one tile throughout, its doorways to other rooms included, picked at random per room
  const auto &sheet = Sys::SpriteStore::instance().get( m_sheet_key );
  std::unordered_map<entt::entity, std::size_t> room_tiles;
  auto sprite_index_at = [&]( sf::Vector2i cell ) -> std::optional<std::size_t>
  {
    auto [it, added] = room_tiles.try_emplace( Utils::University::floor_structure_at( reg, building_sm, cell ), 0 );
    if ( added ) it->second = sheet.get_random_texture_index();
    return it->second;
  };

  build( void_sm, scene_data, gets_tile, sprite_index_at );
}

void FloorMesh::build(
    const PathFinding::SpatialHashGrid &void_sm, const Scene::SceneDataSharedPtr &scene_data, const std::function<bool( sf::Vector2i )> &gets_tile,
    const std::function<std::optional<std::size_t>( sf::Vector2i )> &sprite_index_at
)
{
  if ( not scene_data ) throw std::runtime_error( "FloorMesh: Scene::SceneDataSharedPtr is not initialised" );

  const auto &sheet = Sys::SpriteStore::instance().get( m_sheet_key );

  const auto map_size_grid = scene_data->map_size().first;
  m_mesh.reserve( static_cast<std::size_t>( map_size_grid.x ) * map_size_grid.y * kVerticesPerTile );

  // one generator for the whole floor, rather than seeding a new one per cell
  Cmp::RandomInt rng( 0, 1 );

  for ( const sf::Vector2i cell : Utils::Grid::cells( map_size_grid ) )
  {
    if ( gets_tile and not gets_tile( cell ) ) continue;
    const sf::Vector2f cell_pos = Utils::Grid::cell_to_px( cell );
    if ( not void_sm.at( Cmp::Position( cell_pos, Constants::kGridSizePxF ) ).empty() ) continue;

    // the sheet's quads are in local space from (0, 0): offset them to this cell
    const std::optional<std::size_t> chosen = sprite_index_at ? sprite_index_at( cell ) : std::nullopt;
    const auto &tile = sheet.get_vertex_array( chosen and *chosen < sheet.sheet_size() ? *chosen : sheet.get_random_texture_index( rng ) );
    for ( std::size_t i = 0; i < kVerticesPerTile; ++i )
    {
      m_mesh.push_back( { .position = tile[i].position + cell_pos, .color = sf::Color::White, .texCoords = tile[i].texCoords } );
    }
  }

  SPDLOG_DEBUG( "FloorMesh '{}': {} tiles", m_sheet_key.str(), m_mesh.size() / kVerticesPerTile );
}

void FloorMesh::remove_tile( sf::Vector2f pos )
{
  const sf::Vector2f top_left = Utils::snap_to_grid( pos );
  for ( std::size_t i = 0; i < m_mesh.size(); i += kVerticesPerTile )
  {
    if ( m_mesh[i].position != top_left ) continue;
    m_mesh.erase( m_mesh.begin() + static_cast<std::ptrdiff_t>( i ), m_mesh.begin() + static_cast<std::ptrdiff_t>( i + kVerticesPerTile ) );
    return;
  }
}

void FloorMesh::draw( sf::RenderTarget &target, sf::RenderStates states ) const
{
  if ( m_mesh.empty() ) return;
  states.texture = &Sys::SpriteStore::instance().get( m_sheet_key ).texture();
  target.draw( m_mesh.data(), m_mesh.size(), sf::PrimitiveType::Triangles, states );
}

} // namespace Game::Sprites
