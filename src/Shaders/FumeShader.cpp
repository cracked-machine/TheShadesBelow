#include <Shaders/FumeShader.hpp>

#include <Components/Hazard/FumeCell.hpp>
#include <Components/Hazard/GraveDampCell.hpp>
#include <Components/Persistent/DisplayResolution.hpp>
#include <Components/Position.hpp>
#include <Components/University/SteamVapourCell.hpp>
#include <Shaders/UniformBuilder.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderSystem.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>

#include <entt/entity/registry.hpp>

#include <algorithm>
#include <cmath>

namespace Game::Sprites
{

template <typename FumeType>
void FumeShader<FumeType>::update( entt::registry &reg, sf::Time dt )
{
  m_timer += dt;
  const sf::Vector2u display_size = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg );
  const sf::Vector2f view_center = Sys::RenderSystem::get_world_view().getCenter();
  const sf::Vector2f view_size = Sys::RenderSystem::get_world_view().getSize();
  const sf::Vector2f view_top_left = { view_center.x - ( view_size.x / 2.f ), view_center.y - ( view_size.y / 2.f ) };

  // a cell's fumes bleed into its neighbours, so pad the view by one cell; sized from the view alone, not its position,
  // so the texture isn't resized as the camera scrolls across cells
  const sf::Vector2i origin = Utils::Grid::px_to_cell( view_top_left ) - sf::Vector2i{ 1, 1 };
  const sf::Vector2i size{ static_cast<int>( std::ceil( view_size.x / Constants::kGridSizePxF.x ) ) + 3,
                           static_cast<int>( std::ceil( view_size.y / Constants::kGridSizePxF.y ) ) + 3 };
  const sf::IntRect cells{ origin, size };

  m_density_pixels.assign( static_cast<std::size_t>( size.x ) * static_cast<std::size_t>( size.y ) * 4, 0 );
  bool any_visible = false;
  auto fume_view = reg.view<Cmp::FumeCell, Cmp::Position, FumeType>();
  for ( auto fume_entt : fume_view )
  {
    const auto &[fume_cmp, pos_cmp] = fume_view.template get<Cmp::FumeCell, Cmp::Position>( fume_entt );
    const sf::Vector2i cell = Utils::Grid::px_to_cell( pos_cmp.getCenter() );
    if ( not cells.contains( cell ) ) continue;
    const float fade_in = std::clamp( fume_cmp.age / kFadeIn, 0.f, 1.f );
    const float fade_out = std::clamp( ( fume_cmp.lifetime - fume_cmp.age ) / kFadeOut, 0.f, 1.f );
    const float density = fade_in * fade_out;
    if ( density <= 0.f ) continue;

    const sf::Vector2i texel = cell - origin;
    auto &alpha = m_density_pixels.at( ( static_cast<std::size_t>( ( texel.y * size.x ) + texel.x ) * 4 ) + 3 );
    alpha = std::max( alpha, static_cast<std::uint8_t>( std::lround( density * 255.f ) ) );
    any_visible = true;
  }

  active( any_visible );
  if ( not any_visible ) return;

  const sf::Vector2u texture_size( size );
  if ( m_density_texture.getSize() != texture_size )
  {
    if ( not m_density_texture.resize( texture_size ) )
    {
      SPDLOG_ERROR( "Failed to resize the fume density texture to {}x{}", size.x, size.y );
      active( false );
      return;
    }
    // blend neighbouring cells into one cloud
    m_density_texture.setSmooth( true );
  }
  m_density_texture.update( m_density_pixels.data() );

  // set directly rather than with UniformBuilder, which copies its values: the shader keeps a pointer to the texture
  m_shader.setUniform( "density_cells", m_density_texture );
  Sprites::UniformBuilder{}
      .set( "resolution", sf::Vector2f{ display_size } )
      .set( "time", m_timer.asSeconds() )
      .set( "view_top_left", view_top_left )
      .set( "view_size", view_size )
      .set( "density_origin", sf::Glsl::Ivec2{ origin } )
      .set( "density_size", sf::Glsl::Ivec2{ size } )
      .set( "cell_px", Constants::kGridSizePxF )
      .set( "dark_colour", m_palette.dark )
      .set( "mid_colour", m_palette.mid )
      .set( "pale_colour", m_palette.pale )
      .set( "max_alpha", m_palette.max_alpha )
      .apply( &get_shader() );

  // anchored off the top-left of the world so the (doubled) render texture covers the map edges, as the night static
  set_position( { -200, -100 } );
}

template class FumeShader<Cmp::GraveDampCell>;
template class FumeShader<Cmp::University::SteamVapourCell>;

} // namespace Game::Sprites
