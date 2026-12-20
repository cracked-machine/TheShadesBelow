#include <Shaders/CryptFloodShader.hpp>

#include <Components/Crypt/FloodMap.hpp>
#include <Components/Crypt/Whirlpool.hpp>
#include <Components/Position.hpp>
#include <Components/Persistent/DisplayResolution.hpp>
#include <Shaders/UniformBuilder.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/Render/RenderSystem.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Utils.hpp>

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <cmath>

namespace Game::Sprites
{

namespace
{
//! @brief Texel alpha for each Cmp::Crypt::FloodDepth: the shader reads ~0.5 as shallow and 1.0 as deep
constexpr std::uint8_t kShallowAlpha = 128;
constexpr std::uint8_t kDeepAlpha = 255;
} // namespace

void CryptFloodShader::update( entt::registry &reg, sf::Time dt )
{
  m_timer += dt;

  const auto *flood = Utils::get_flood_map( reg );
  active( flood != nullptr );
  if ( not flood ) return;

  const sf::Vector2u display_size = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg );
  const sf::Vector2f view_center = Sys::RenderSystem::get_world_view().getCenter();
  const sf::Vector2f view_size = Sys::RenderSystem::get_world_view().getSize();
  const sf::Vector2f view_top_left = { view_center.x - ( view_size.x / 2.f ), view_center.y - ( view_size.y / 2.f ) };

  // pad the view by a cell so the filtered edge blends into its neighbours; sized from the view alone, not its
  // position, so the texture isn't resized as the camera scrolls across cells
  const sf::Vector2i origin = Utils::Grid::px_to_cell( view_top_left ) - sf::Vector2i{ 1, 1 };
  const sf::Vector2i size{ static_cast<int>( std::ceil( view_size.x / Constants::kGridSizePxF.x ) ) + 3,
                           static_cast<int>( std::ceil( view_size.y / Constants::kGridSizePxF.y ) ) + 3 };

  m_depth_pixels.assign( static_cast<std::size_t>( size.x ) * static_cast<std::size_t>( size.y ) * 4, 0 );
  for ( int y = 0; y < size.y; ++y )
  {
    for ( int x = 0; x < size.x; ++x )
    {
      std::uint8_t alpha = 0;
      switch ( flood->depth_at( origin + sf::Vector2i{ x, y } ) )
      {
        case Cmp::Crypt::FloodDepth::LOW:
          alpha = kShallowAlpha;
          break;
        case Cmp::Crypt::FloodDepth::HIGH:
          alpha = kDeepAlpha;
          break;
        case Cmp::Crypt::FloodDepth::NONE:
          break;
      }
      m_depth_pixels[( static_cast<std::size_t>( ( y * size.x ) + x ) * 4 ) + 3] = alpha;
    }
  }

  const sf::Vector2u texture_size( size );
  if ( m_depth_texture.getSize() != texture_size )
  {
    if ( not m_depth_texture.resize( texture_size ) )
    {
      SPDLOG_ERROR( "Failed to resize the crypt flood depth texture to {}x{}", size.x, size.y );
      active( false );
      return;
    }
    // blend neighbouring depths into smooth shores
    m_depth_texture.setSmooth( true );
  }
  m_depth_texture.update( m_depth_pixels.data() );

  // whirlpools: centre (px), radius (px) and a 0..1 phase that varies each one's look and spin direction. Always the
  // full array, so the uniform is never empty; whirlpool_count says how many are real
  m_whirlpools.assign( kMaxWhirlpools, sf::Glsl::Vec4{} );
  int whirlpool_count = 0;
  for ( auto [whirlpool_entt, whirlpool_cmp, pos_cmp] : reg.view<Cmp::Crypt::Whirlpool, Cmp::Position>().each() )
  {
    if ( whirlpool_count >= static_cast<int>( kMaxWhirlpools ) ) break;
    const sf::Vector2f centre = pos_cmp.getCenter();
    const float phase = std::fmod( std::abs( ( centre.x * 0.1373f ) + ( centre.y * 0.2719f ) ), 1.f );
    m_whirlpools[static_cast<std::size_t>( whirlpool_count++ )] = sf::Glsl::Vec4{ centre.x, centre.y, whirlpool_cmp.size_px * 0.5f, phase };
  }

  // set directly rather than with UniformBuilder, which copies its values: the shader keeps a pointer to the texture
  m_shader.setUniform( "depth_cells", m_depth_texture );
  Sprites::UniformBuilder{}
      .set( "resolution", sf::Vector2f{ display_size } )
      .set( "time", m_timer.asSeconds() )
      .set( "view_top_left", view_top_left )
      .set( "view_size", view_size )
      .set( "depth_origin", sf::Glsl::Ivec2{ origin } )
      .set( "depth_size", sf::Glsl::Ivec2{ size } )
      .set( "cell_px", Constants::kGridSizePxF )
      .set( "whirlpools", m_whirlpools )
      .set( "whirlpool_count", whirlpool_count )
      .apply( &get_shader() );

  // anchored off the top-left of the world so the (doubled) render texture covers the map edges, as the night static
  set_position( { -200, -100 } );
}

} // namespace Game::Sprites
