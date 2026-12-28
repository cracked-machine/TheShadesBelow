#include <Components/Random.hpp>
#include <SFML/Graphics.hpp>
#include <SFML/System/Vector2.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Utils/Constants.hpp>
#include <algorithm>
#include <iterator>
#include <numeric>
#include <ranges>
#include <utility>

#include <spdlog/spdlog.h>

namespace Game::Sprites
{

SpriteSheet::SpriteSheet( Sys::SpriteKey type, std::string display_name, ZOrderMode zorder_mode, std::vector<float> zorder_list,
                          const std::filesystem::path &spritesheet_png, const std::vector<uint32_t> &spritesheet_selections, sf::Vector2i grid_size,
                          unsigned int indices_per_sequence, std::vector<bool> walking_collision_mask, std::vector<bool> flying_collision_mask,
                          sf::Vector2i door_position, std::vector<sf::Vector2f> particle_offsets, float framerate,
                          std::vector<sf::Vector2f> talisman_offsets, const std::vector<float> &weights, sf::Vector2f render_offset )
    : m_sprite_type{ std::move( type ) },
      m_display_name( std::move( display_name ) ),
      m_zorder_mode( zorder_mode ),
      m_zorder_list( std::move( zorder_list ) ),
      m_grid_size{ grid_size },
      m_indices_per_sequence{ indices_per_sequence },
      m_walking_collision_mask{ normalise_collision_mask( std::move( walking_collision_mask ), grid_size, m_sprite_type, "walking_collision_mask" ) },
      m_flying_collision_mask{ normalise_collision_mask( std::move( flying_collision_mask ), grid_size, m_sprite_type, "flying_collision_mask" ) },
      m_door_position( door_position ),
      m_particle_offsets( std::move( particle_offsets ) ),
      m_talisman_offsets( std::move( talisman_offsets ) ),
      m_render_offset( render_offset ),
      m_framerate{ normalise_framerate( framerate, indices_per_sequence, m_sprite_type ) }
{
  m_spritesheet_texture = std::make_unique<sf::Texture>();
  if ( !m_spritesheet_texture->loadFromFile( spritesheet_png ) )
  {
    SPDLOG_ERROR( "Unable to load spritesheet texture {}", spritesheet_png.string() );
    throw std::runtime_error( "Unable to load spritesheet texture: " + spritesheet_png.string() );
  }
  m_spritesheet_texture->setSmooth( false );
  SPDLOG_DEBUG( "Loaded spritesheet texture: {}", tilemap_path.string() );
  if ( !add_sprite( spritesheet_selections ) )
  {
    SPDLOG_CRITICAL( "Failed to add sprite: {}", spritesheet_png.string() );
    throw std::runtime_error( "Failed to add sprite: " + spritesheet_png.string() );
  }
  if ( not weights.empty() )
  {
    if ( weights.size() != m_va_list.size() )
    {
      throw std::runtime_error( "Sprite '" + m_sprite_type.str() + "': 'weights' has " + std::to_string( weights.size() ) +
                                " entries but 'sprite_indices' has " + std::to_string( m_va_list.size() ) );
    }
    m_pick_weights.emplace( weights.begin(), weights.end() );
  }
}

SpriteSheet::SpriteSheet( Sys::SpriteKey type, std::string display_name, ZOrderMode zorder_mode, std::vector<float> zorder_list,
                          sf::Texture tilemap_texture, const std::vector<uint32_t> &tilemap_picks, sf::Vector2i grid_size,
                          unsigned int indices_per_sequence, std::vector<bool> walking_collision_mask, std::vector<bool> flying_collision_mask,
                          sf::Vector2i door_position, std::vector<sf::Vector2f> particle_offsets, float framerate,
                          std::vector<sf::Vector2f> talisman_offsets, sf::Vector2f render_offset )
    : m_sprite_type{ std::move( type ) },
      m_display_name( std::move( display_name ) ),
      m_zorder_mode( zorder_mode ),
      m_zorder_list( std::move( zorder_list ) ),
      m_grid_size{ grid_size },
      m_indices_per_sequence{ indices_per_sequence },
      m_walking_collision_mask{ normalise_collision_mask( std::move( walking_collision_mask ), grid_size, m_sprite_type, "walking_collision_mask" ) },
      m_flying_collision_mask{ normalise_collision_mask( std::move( flying_collision_mask ), grid_size, m_sprite_type, "flying_collision_mask" ) },
      m_door_position( door_position ),
      m_particle_offsets( std::move( particle_offsets ) ),
      m_talisman_offsets( std::move( talisman_offsets ) ),
      m_render_offset( render_offset ),
      m_framerate{ normalise_framerate( framerate, indices_per_sequence, m_sprite_type ) }
{
  SPDLOG_DEBUG( "Loaded tilemap texture" );
  m_spritesheet_texture = std::make_shared<sf::Texture>( std::move( tilemap_texture ) );
  m_spritesheet_texture->setSmooth( false );
  if ( !add_sprite( tilemap_picks ) )
  {
    SPDLOG_CRITICAL( "Failed to load tilemap" );
    throw std::runtime_error( "Failed to load tilemap" );
  }
}

float SpriteSheet::normalise_framerate( float framerate, unsigned int indices_per_sequence, const Sys::SpriteKey &type )
{
  // a single frame has nothing to animate
  if ( indices_per_sequence <= 1 )
  {
    if ( framerate != 0.f ) { SPDLOG_WARN( "{} has a single frame, ignoring framerate {}", type.str(), framerate ); }
    return 0.f;
  }

  if ( framerate < 0.f )
  {
    SPDLOG_WARN( "{} has a negative framerate {}, treating it as 0", type.str(), framerate );
    return 0.f;
  }
  return framerate;
}

std::vector<bool> SpriteSheet::normalise_collision_mask( std::vector<bool> collision_mask, sf::Vector2i grid_size, const Sys::SpriteKey &type,
                                                         std::string_view field )
{
  const auto cell_count = static_cast<std::size_t>( grid_size.x * grid_size.y );

  // omitted: readers decide what an empty mask means (walking: every cell collides)
  if ( collision_mask.empty() ) return collision_mask;

  // shortcut: a single entry applies to every cell
  if ( collision_mask.size() == 1 )
  {
    collision_mask.assign( cell_count, collision_mask.front() );
    return collision_mask;
  }

  if ( collision_mask.size() < cell_count )
  {
    SPDLOG_ERROR( "{} {} has {} entries, expected 1 or at least {}", type.str(), field, collision_mask.size(), cell_count );
    throw std::runtime_error( "Invalid " + std::string( field ) + " for " + type.str() + ": expected 1 or at least " + std::to_string( cell_count ) +
                              " entries, got " + std::to_string( collision_mask.size() ) );
  }
  return collision_mask;
}

bool SpriteSheet::add_sprite( const std::vector<uint32_t> &tilemap_picks )
{
  if ( tilemap_picks.empty() )
  {
    SPDLOG_WARN( "Empty tilemap_picks provided" );
    return false;
  }

  SPDLOG_DEBUG( "{} requested {} tiles", m_sprite_type, tilemap_picks.size() );
  for ( const auto &tile_idx : tilemap_picks )
  {
    sf::Vector2u kGridSquareSizePixels{ Constants::kGridSizePx.x * m_grid_size.x, Constants::kGridSizePx.y * m_grid_size.y };

    sf::VertexArray current_va( sf::PrimitiveType::Triangles, 6 );

    // Calculate texture coordinates based on 16x16 base tile grid (not sprite grid)
    const int base_tiles_per_row = m_spritesheet_texture->getSize().x / Constants::kGridSizePx.x;
    const int base_tile_x = tile_idx % base_tiles_per_row;
    const int base_tile_y = tile_idx / base_tiles_per_row;

    const int tu = base_tile_x * Constants::kGridSizePx.x;
    const int tv = base_tile_y * Constants::kGridSizePx.y;

    // draw the two triangles within local space using the sprite dimensions
    current_va[0].position = sf::Vector2f( 0, 0 );
    current_va[1].position = sf::Vector2f( kGridSquareSizePixels.x, 0 );
    current_va[2].position = sf::Vector2f( 0, kGridSquareSizePixels.y );
    current_va[3].position = sf::Vector2f( 0, kGridSquareSizePixels.y );
    current_va[4].position = sf::Vector2f( kGridSquareSizePixels.x, 0 );
    current_va[5].position = sf::Vector2f( kGridSquareSizePixels.x, kGridSquareSizePixels.y );

    current_va[0].texCoords = sf::Vector2f( tu, tv );
    current_va[1].texCoords = sf::Vector2f( tu + kGridSquareSizePixels.x, tv );
    current_va[2].texCoords = sf::Vector2f( tu, tv + kGridSquareSizePixels.y );
    current_va[3].texCoords = sf::Vector2f( tu, tv + kGridSquareSizePixels.y );
    current_va[4].texCoords = sf::Vector2f( tu + kGridSquareSizePixels.x, tv );
    current_va[5].texCoords = sf::Vector2f( tu + kGridSquareSizePixels.x, tv + kGridSquareSizePixels.y );

    SPDLOG_DEBUG( "Added sprite index {} at texture coords ({}, {})", tile_idx, tu, tv );
    SPDLOG_DEBUG( "Sprite vertex positions: [({}, {}) to  ({}, {})]", current_va[0].position.x, current_va[0].position.y, current_va[5].position.x,
                  current_va[5].position.y );

    m_va_list.push_back( current_va );
  }
  SPDLOG_DEBUG( "Created {} sprites ", m_va_list.size() );
  return true;
}

unsigned int SpriteSheet::top_gap( std::size_t index ) const
{
  const sf::VertexArray &va = get_vertex_array( index );
  const sf::Vector2u origin( va[0].texCoords );
  const sf::Vector2u size( va[5].texCoords - va[0].texCoords );
  const sf::Image image = texture().copyToImage();

  for ( unsigned int y = 0; y < size.y; ++y )
  {
    for ( unsigned int x = 0; x < size.x; ++x )
    {
      if ( image.getPixel( { origin.x + x, origin.y + y } ).a > 0 ) return y;
    }
  }
  return size.y;
}

std::size_t SpriteSheet::get_random_texture_index() const
{
  Cmp::RandomInt rng( 0, static_cast<int>( sheet_size() ) - 1 );
  if ( m_pick_weights ) return get_random_texture_index( rng );
  // unweighted: keep drawing through rng.gen() so seeded sequences are unchanged
  return static_cast<std::size_t>( rng.gen() );
}

std::size_t SpriteSheet::get_random_texture_index( Cmp::RandomInt &rng ) const
{
  if ( m_pick_weights ) return std::discrete_distribution<std::size_t>{}( rng, *m_pick_weights );
  return std::uniform_int_distribution<std::size_t>{ 0, sheet_size() - 1 }( rng );
}

std::vector<std::size_t> SpriteSheet::get_random_texture_indices( std::size_t count ) const
{
  count = std::min( count, sheet_size() );
  std::vector<std::size_t> result( sheet_size() );
  std::iota( result.begin(), result.end(), std::size_t{ 0 } );

  // Cmp::Random satisfies UniformRandomBitGenerator, so it can drive the STL algorithms directly
  // and still honours the global seed. The arguments here are not used.
  Cmp::RandomInt rng( 0, 1 );

  // Sample without replacement: shuffle all indices and keep the first `count`.
  // (std::ranges::sample over views::iota<size_t> fails on MinGW: its difference type is __int128,
  // so the iterator isn't a legacy ForwardIterator and libstdc++'s std::sample rejects it.)
  std::ranges::shuffle( result, rng );
  result.resize( count );
  return result;
}

} // namespace Game::Sprites