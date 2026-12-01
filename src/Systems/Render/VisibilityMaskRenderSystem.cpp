#include <Components/AnimData.hpp>
#include <Components/NoRender.hpp>
#include <Components/Position.hpp>
#include <Components/Village/Building.hpp>
#include <Components/Village/VisibilityMask.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/Render/RenderGameSystem.hpp>
#include <Systems/Render/VisibilityMaskRenderSystem.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Systems/Stores/SystemStore.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Optimizations.hpp>
#include <Utils/Player.hpp>

#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <entt/entity/registry.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace Game::Sys
{

VisibilityMaskRenderSystem::VisibilityMaskRenderSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank, Store &sys )
    : RenderSystem( reg, window, sound_bank ),
      m_sys( sys )
{
}

void VisibilityMaskRenderSystem::update( sf::Time dt )
{
  for ( auto [mask_entt, mask_cmp] : reg().view<Cmp::Village::VisibilityMask>().each() )
  {
    const bool inside = find_player_building( mask_cmp );
    update_fade( mask_cmp, inside, dt );
    reset_heights();
    fill_outside_heights();
    fill_inside_heights( mask_cmp );
    rebuild_vertices( mask_cmp );
  }
}

void VisibilityMaskRenderSystem::draw( const Cmp::Village::VisibilityMask &mask_cmp )
{
  draw_world( mask_cmp.vertices );
  // a player flying over a roof must not be hidden by it
  if ( Utils::Player::is_flying_elevated( reg() ) )
  {
    m_sys.find<Store::Type::RenderGameSystem>().draw_animated_sprite( Utils::Player::get_entity( reg() ) );
  }
  else { draw_player_outside_building( mask_cmp ); }
}

bool VisibilityMaskRenderSystem::find_player_building( Cmp::Village::VisibilityMask &mask_cmp )
{
  // doorway cells count as inside; flying above the roof does not
  if ( Utils::Player::is_flying_elevated( reg() ) ) return false;

  const sf::Vector2f player_centre = Utils::Player::get_position( reg() ).getCenter();
  for ( auto [building_entt, building_cmp] : reg().view<Cmp::Village::Building>().each() )
  {
    if ( not building_cmp.exterior().contains( player_centre ) ) continue;
    mask_cmp.building = building_entt;
    return true;
  }
  return false;
}

void VisibilityMaskRenderSystem::update_fade( Cmp::Village::VisibilityMask &mask_cmp, bool inside, sf::Time dt )
{
  const float step = dt.asSeconds() / Cmp::Village::VisibilityMask::kFadeSeconds;
  if ( not mask_cmp.initialised ) { mask_cmp.inside_fraction = inside ? 1.f : 0.f; }
  else { mask_cmp.inside_fraction = std::clamp( mask_cmp.inside_fraction + ( inside ? step : -step ), 0.f, 1.f ); }
  mask_cmp.initialised = true;
}

void VisibilityMaskRenderSystem::reset_heights()
{
  const sf::FloatRect view_bounds = Utils::calculate_view_bounds( s_world_view );
  const sf::Vector2i first = Utils::Grid::px_to_cell( view_bounds.position ) - sf::Vector2i{ 1, 1 };
  const sf::Vector2i last = Utils::Grid::px_to_cell( view_bounds.position + view_bounds.size ) + sf::Vector2i{ 1, 1 };
  m_view_cells = { first, last - first + sf::Vector2i{ 1, 1 } };

  const std::size_t cell_count = static_cast<std::size_t>( m_view_cells.size.x ) * static_cast<std::size_t>( m_view_cells.size.y );
  m_outside_heights.assign( cell_count, 0.f );
  m_inside_heights.assign( cell_count, Constants::kGridSizePxF.y );
}

void VisibilityMaskRenderSystem::fill_outside_heights()
{
  for ( auto [building_entt, building_cmp] : reg().view<Cmp::Village::Building>().each() )
  {
    const sf::IntRect interior = building_cmp.interior_cells();
    set_cells( m_outside_heights, interior, Constants::kGridSizePxF.y );
    set_cap_gaps( m_outside_heights, building_cmp, interior );
  }
}

void VisibilityMaskRenderSystem::fill_inside_heights( const Cmp::Village::VisibilityMask &mask_cmp )
{
  const auto *building_cmp = find_building( mask_cmp );
  if ( building_cmp == nullptr ) return;

  set_cells( m_inside_heights, building_cmp->exterior_cells(), 0.f );
  const sf::IntRect footprint = building_cmp->footprint_cells();
  set_cap_gaps( m_inside_heights, *building_cmp, { footprint.position, { footprint.size.x, 1 } } );
}

void VisibilityMaskRenderSystem::set_cells( std::vector<float> &heights, const sf::IntRect &cells, float height ) const
{
  const auto visible = cells.findIntersection( m_view_cells );
  if ( not visible ) return;
  for ( int cy = visible->position.y; cy < visible->position.y + visible->size.y; ++cy )
  {
    for ( int cx = visible->position.x; cx < visible->position.x + visible->size.x; ++cx )
    {
      heights[cell_index( { cx, cy } )] = height;
    }
  }
}

void VisibilityMaskRenderSystem::set_cap_gaps( std::vector<float> &heights, const Cmp::Village::Building &building_cmp, const sf::IntRect &cells )
{
  if ( not cells.findIntersection( m_view_cells ) ) return;
  const float gap = cap_gap();
  for ( auto cap_entt : building_cmp.m_cap_entities )
  {
    if ( not reg().valid( cap_entt ) or not reg().all_of<Cmp::Position, Cmp::AnimData>( cap_entt ) ) continue;
    const sf::Vector2i cap_cell = Utils::Grid::px_to_cell( reg().get<Cmp::Position>( cap_entt ).position );
    if ( cells.contains( cap_cell ) and m_view_cells.contains( cap_cell ) ) heights[cell_index( cap_cell )] = gap;
  }
}

void VisibilityMaskRenderSystem::rebuild_vertices( Cmp::Village::VisibilityMask &mask_cmp ) const
{
  mask_cmp.vertices.clear();
  for ( int cy = m_view_cells.position.y; cy < m_view_cells.position.y + m_view_cells.size.y; ++cy )
  {
    for ( int cx = m_view_cells.position.x; cx < m_view_cells.position.x + m_view_cells.size.x; ++cx )
    {
      const std::size_t idx = cell_index( { cx, cy } );
      const float outside_height = m_outside_heights[idx];
      const float inside_height = m_inside_heights[idx];
      const sf::Vector2f cell_px = Utils::Grid::cell_to_px( sf::Vector2i{ cx, cy } );
      const float right = cell_px.x + Constants::kGridSizePxF.x;

      // the part both masks cover is always black; below it, only the taller mask's share of the fade
      const float shared_bottom = cell_px.y + std::min( outside_height, inside_height );
      const float taller_bottom = cell_px.y + std::max( outside_height, inside_height );
      const float taller_alpha = inside_height > outside_height ? mask_cmp.inside_fraction : 1.f - mask_cmp.inside_fraction;
      add_quad( mask_cmp.vertices, cell_px, { right, shared_bottom }, 1.f );
      add_quad( mask_cmp.vertices, { cell_px.x, shared_bottom }, { right, taller_bottom }, taller_alpha );
    }
  }
}

void VisibilityMaskRenderSystem::add_quad( sf::VertexArray &vertices, sf::Vector2f top_left, sf::Vector2f bottom_right, float alpha )
{
  if ( alpha <= 0.f or bottom_right.y <= top_left.y ) return;
  const sf::Color color( 0, 0, 0, static_cast<std::uint8_t>( std::lround( std::min( alpha, 1.f ) * 255.f ) ) );
  const sf::Vector2f top_right{ bottom_right.x, top_left.y };
  const sf::Vector2f bottom_left{ top_left.x, bottom_right.y };
  const std::array<sf::Vector2f, 6> corners{ top_left, top_right, bottom_left, bottom_left, top_right, bottom_right };
  for ( const auto &corner : corners )
  {
    vertices.append( sf::Vertex{ corner, color } );
  }
}

void VisibilityMaskRenderSystem::draw_player_outside_building( const Cmp::Village::VisibilityMask &mask_cmp )
{
  // only the inside mask can cover the player
  if ( mask_cmp.inside_fraction <= 0.f ) return;
  const auto *building_cmp = find_building( mask_cmp );
  if ( building_cmp == nullptr ) return;
  const entt::entity player_entt = Utils::Player::get_entity( reg() );
  if ( reg().all_of<Cmp::NoRender>( player_entt ) or not reg().all_of<Cmp::Position, Cmp::AnimData>( player_entt ) ) return;

  // building exterior as fractions of the view, clipped to it: scissor rects must stay within 0..1
  const sf::FloatRect view_bounds = Utils::calculate_view_bounds( s_world_view );
  const sf::FloatRect exterior = building_cmp->exterior();
  const sf::Vector2f tl = view_fraction( view_bounds, exterior.position );
  const sf::Vector2f br = view_fraction( view_bounds, exterior.position + exterior.size );

  // clip to the areas above, below, left and right of the building, so the player still sorts behind its caps inside
  const std::array<sf::FloatRect, 4> strips{ sf::FloatRect{ { 0.f, 0.f }, { 1.f, tl.y } }, sf::FloatRect{ { 0.f, br.y }, { 1.f, 1.f - br.y } },
                                             sf::FloatRect{ { 0.f, tl.y }, { tl.x, br.y - tl.y } },
                                             sf::FloatRect{ { br.x, tl.y }, { 1.f - br.x, br.y - tl.y } } };
  auto &render_game_sys = m_sys.find<Store::Type::RenderGameSystem>();
  const sf::FloatRect previous_scissor = s_world_view.getScissor();
  for ( const auto &strip : strips )
  {
    if ( strip.size.x <= 0.f or strip.size.y <= 0.f ) continue;
    s_world_view.setScissor( strip );
    render_game_sys.draw_animated_sprite( player_entt );
  }
  s_world_view.setScissor( previous_scissor );
}

const Cmp::Village::Building *VisibilityMaskRenderSystem::find_building( const Cmp::Village::VisibilityMask &mask_cmp ) const
{
  return reg().valid( mask_cmp.building ) ? reg().try_get<Cmp::Village::Building>( mask_cmp.building ) : nullptr;
}

std::size_t VisibilityMaskRenderSystem::cell_index( sf::Vector2i cell ) const
{
  const sf::Vector2i offset = cell - m_view_cells.position;
  return static_cast<std::size_t>( ( offset.y * m_view_cells.size.x ) + offset.x );
}

sf::Vector2f VisibilityMaskRenderSystem::view_fraction( const sf::FloatRect &view_bounds, sf::Vector2f world_px )
{
  const sf::Vector2f fraction = ( world_px - view_bounds.position ).componentWiseDiv( view_bounds.size );
  return { std::clamp( fraction.x, 0.f, 1.f ), std::clamp( fraction.y, 0.f, 1.f ) };
}

float VisibilityMaskRenderSystem::cap_gap()
{
  if ( m_cap_gap ) return *m_cap_gap;

  const auto &ss_cap = Sys::SpriteStore::instance().get( "sprite.village.building.wall.cap" );
  const sf::Image image = ss_cap.texture().copyToImage();
  const sf::Vector2u origin( ss_cap.get_vertex_array( 0 )[0].texCoords );

  // rows above the first one with a visible pixel
  unsigned int gap = 0;
  while ( gap < Constants::kGridSizePx.y and row_is_transparent( image, origin, gap ) )
  {
    ++gap;
  }
  m_cap_gap = static_cast<float>( gap );
  return *m_cap_gap;
}

bool VisibilityMaskRenderSystem::row_is_transparent( const sf::Image &image, sf::Vector2u origin, unsigned int y )
{
  for ( unsigned int x = 0; x < Constants::kGridSizePx.x; ++x )
  {
    if ( image.getPixel( { origin.x + x, origin.y + y } ).a > 0 ) return false;
  }
  return true;
}

} // namespace Game::Sys
