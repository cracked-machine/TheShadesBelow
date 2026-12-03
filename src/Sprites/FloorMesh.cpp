#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <SceneControl/SceneData.hpp>
#include <Sprites/FloorMesh.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Utils.hpp>

#include <SFML/Graphics/RenderTarget.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <stdexcept>

namespace Game::Sprites
{

namespace
{
//! @brief Vertices per floor tile: two triangles.
constexpr std::size_t kVerticesPerTile = 6;
} // namespace

FloorMesh::FloorMesh( const PathFinding::SpatialHashGrid &void_sm, const Scene::SceneDataSharedPtr &scene_data,
                      const Sys::SpriteKey &sheet_key )
    : m_sheet_key{ sheet_key }
{
  if ( not scene_data ) throw std::runtime_error( "FloorMesh: Scene::SceneDataSharedPtr is not initialised" );

  const auto &sheet = Sys::SpriteStore::instance().get( sheet_key );

  const auto map_size_grid = scene_data->map_size().first;
  m_mesh.reserve( static_cast<std::size_t>( map_size_grid.x ) * map_size_grid.y * kVerticesPerTile );

  // one generator for the whole floor, rather than seeding a new one per cell
  Cmp::RandomInt rng( 0, 1 );

  for ( unsigned int x = 0; x < map_size_grid.x; ++x )
  {
    for ( unsigned int y = 0; y < map_size_grid.y; ++y )
    {
      const sf::Vector2f cell_pos{ static_cast<float>( x ) * Constants::kGridSizePxF.x, static_cast<float>( y ) * Constants::kGridSizePxF.y };
      if ( not void_sm.at( Cmp::Position( cell_pos, Constants::kGridSizePxF ) ).empty() ) continue;

      // the sheet's quads are in local space from (0, 0): offset them to this cell
      const auto &tile = sheet.get_vertex_array( sheet.get_random_texture_index( rng ) );
      for ( std::size_t i = 0; i < kVerticesPerTile; ++i )
      {
        m_mesh.push_back( { .position = tile[i].position + cell_pos, .color = sf::Color::White, .texCoords = tile[i].texCoords } );
      }
    }
  }

  SPDLOG_DEBUG( "FloorMesh '{}': {} tiles", sheet_key.str(), m_mesh.size() / kVerticesPerTile );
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
