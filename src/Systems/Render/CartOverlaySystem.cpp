#include <Components/Cart/Barrel.hpp>
#include <Components/Cart/BarrelOverlayOpen.hpp>
#include <Components/Cart/MultiBlock.hpp>
#include <Systems/Render/CartOverlaySystem.hpp>

#include <algorithm>

namespace Game::Sys
{

CartOverlaySystem::CartOverlaySystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BarrelOverlayBase( reg, window, sound_bank )
{
}

void CartOverlaySystem::update( [[maybe_unused]] sf::Time dt )
{
  auto cart_view = reg().view<Cmp::Cart::MultiBlock, Cmp::Cart::BarrelOverlayOpen>();
  const auto cart_entt = cart_view.front();
  if ( cart_entt == entt::null ) { return; }

  // view order is the order CartHorseSystem fills the barrels in, so they fill from the left
  m_barrels.clear();
  for ( auto [barrel_entt, barrel_cmp] : reg().view<Cmp::Cart::Barrel>().each() )
  {
    m_barrels.push_back( barrel_cmp );
  }
  if ( m_barrels.empty() ) { return; }

  const float scale = Render::UiLayout::ui_scale( m_window.getSize() );
  const sf::Vector2f row_size = barrel_row_size( m_barrels.size(), scale );

  // ImGui draws in window pixels, so follow the cart's centre through the world view as the camera moves
  const sf::Vector2f cart_center( m_window.mapCoordsToPixel( cart_view.get<Cmp::Cart::MultiBlock>( cart_entt ).getCenter(), get_world_view() ) );
  // centred on the cart, but kept on screen: the row grows by a barrel per level
  const sf::Vector2f max_top_left( std::max( 0.f, static_cast<float>( m_window.getSize().x ) - row_size.x ),
                                   std::max( 0.f, static_cast<float>( m_window.getSize().y ) - row_size.y ) );
  const sf::Vector2f centred = cart_center - ( row_size / 2.f );
  const sf::Vector2f top_left( std::clamp( centred.x, 0.f, max_top_left.x ), std::clamp( centred.y, 0.f, max_top_left.y ) );

  begin_overlay_window( "##cart_barrels" );
  draw_barrel_row( m_barrels, top_left, scale, std::nullopt );
  end_overlay_window();
}

} // namespace Game::Sys
