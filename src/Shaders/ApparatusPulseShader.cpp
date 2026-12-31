#include <Components/Persistent/DisplayResolution.hpp>
#include <Components/Position.hpp>
#include <Components/University/Apparatus.hpp>
#include <Components/University/ApparatusConfig.hpp>
#include <Components/University/Room.hpp>
#include <Shaders/ApparatusPulseShader.hpp>
#include <Shaders/UniformBuilder.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderSystem.hpp>
#include <Systems/Stores/ApparatusStore.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Maths.hpp>
#include <Utils/Player.hpp>
#include <Utils/Sight.hpp>

#include <SFML/Graphics/Glsl.hpp>
#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <limits>

namespace Game::Sprites
{

void ApparatusPulseShader::update( entt::registry &reg, sf::Time dt )
{
  using State = Cmp::University::Apparatus::State;

  // the warming up apparatus nearest the player. Once it runs nothing is followed, and the tint fades out
  const sf::Vector2f player_px = Utils::Player::get_position( reg ).getCenter();
  float nearest = std::numeric_limits<float>::max();
  float target_strength = 0.f;
  for ( auto [apparatus_entt, apparatus_cmp, pos_cmp] : reg.view<Cmp::University::Apparatus, Cmp::Position>().each() )
  {
    if ( apparatus_cmp.state != State::WARMUP ) continue;
    const auto *room_cmp = reg.try_get<Cmp::University::Room>( apparatus_cmp.room );
    if ( not room_cmp ) continue;
    const float distance = ( pos_cmp.getCenter() - player_px ).length();
    if ( distance >= nearest ) continue;
    nearest = distance;

    const auto &config = Sys::ApparatusStore::instance().get( apparatus_cmp.type );
    const auto &tint = config.warmup.tint;
    m_room_cells = static_cast<const sf::IntRect &>( *room_cmp );
    m_colour = sf::Vector3f( tint.colour.r / 255.f, tint.colour.g / 255.f, tint.colour.b / 255.f );
    m_pulse_hz = tint.pulse_hz;
    m_trough = tint.trough;
    m_edge_px = tint.edge_cells * Constants::kGridSizePxF.x;
    m_add_weight = tint.add_weight;
    m_fade_rate = tint.fade_rate;
    m_off_strength = tint.off_strength;
    // growing through the warmup
    target_strength = tint.strength * std::min( apparatus_cmp.elapsed / config.warmup.duration, 1.f );
  }

  m_strength = Utils::Maths::exp_decay( m_strength, target_strength, m_fade_rate, dt.asSeconds() );
  if ( target_strength <= 0.f and m_strength < m_off_strength ) m_strength = 0.f;
  active( m_strength > 0.f );
  if ( not active() ) return;

  m_phase += m_pulse_hz * dt.asSeconds();
  // keep float precision: only the fractional part matters to the shader
  if ( m_phase > 1000.f ) m_phase -= 1000.f;

  update_cap_texture( reg );

  // the real (map-clamped) view: the room is fixed in the world
  const sf::View &view = Sys::RenderSystem::get_world_view();
  const sf::Vector2f view_size = view.getSize();
  const sf::Vector2f view_top_left = view.getCenter() - ( view_size / 2.f );
  const sf::FloatRect room_px = Utils::Grid::cell_to_px( m_room_cells );

  Sprites::UniformBuilder{}
      .set( "resolution", sf::Vector2f( Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg ) ) )
      .set( "view_top_left", view_top_left )
      .set( "view_size", view_size )
      .set( "room_px", sf::Glsl::Vec4( room_px.position.x, room_px.position.y, room_px.size.x, room_px.size.y ) )
      .set( "edge_px", m_edge_px )
      .set( "colour", sf::Glsl::Vec3( m_colour ) )
      .set( "strength", m_strength )
      .set( "phase", m_phase )
      .set( "trough", m_trough )
      .set( "add_weight", m_add_weight )
      .apply( &get_shader() );
  set_position( { 0.f, 0.f } );
}

void ApparatusPulseShader::update_cap_texture( entt::registry &reg )
{
  // rebuilt every frame the pulse shows (not only when the room changes): a bomb can take a wall, and its cap, away
  const sf::Vector2u texture_size( m_room_cells.size );
  if ( m_cap_texture.getSize() != texture_size and not m_cap_texture.resize( texture_size ) )
  {
    SPDLOG_ERROR( "Failed to resize the apparatus pulse cap texture to {}x{}", texture_size.x, texture_size.y );
    // cap_size of zero: the shader treats every cell as uncapped
    m_shader.setUniform( "cap_size", sf::Glsl::Ivec2{ 0, 0 } );
    return;
  }

  m_cap_pixels.assign( static_cast<std::size_t>( texture_size.x ) * texture_size.y * 4, 0 );
  for ( const sf::FloatRect &cap : Utils::Sight::collect_caps( reg ) )
  {
    const sf::Vector2i cell = Utils::Grid::px_to_cell( cap.getCenter() );
    if ( not m_room_cells.contains( cell ) ) continue;
    const sf::Vector2i texel = cell - m_room_cells.position;
    m_cap_pixels.at( static_cast<std::size_t>( ( texel.y * m_room_cells.size.x ) + texel.x ) * 4 ) = 255;
  }
  m_cap_texture.update( m_cap_pixels.data() );
  if ( not m_cap_gap_px )
  {
    m_cap_gap_px = static_cast<float>( Sys::SpriteStore::instance().get( "sprite.university.building.wall.cap" ).top_gap( 0 ) );
  }

  // set directly rather than with UniformBuilder, which copies its values: the shader keeps a pointer to the texture
  m_shader.setUniform( "cap_cells", m_cap_texture );
  m_shader.setUniform( "cap_origin", sf::Glsl::Ivec2{ m_room_cells.position } );
  m_shader.setUniform( "cap_size", sf::Glsl::Ivec2{ m_room_cells.size } );
  m_shader.setUniform( "cell_px", Constants::kGridSizePxF );
  m_shader.setUniform( "cap_gap_px", *m_cap_gap_px );
}

} // namespace Game::Sprites
