#include <Components/Hazard/GraveDampCell.hpp>
#include <Components/Persistent/DisplayResolution.hpp>
#include <Components/University/SteamVapourCell.hpp>
#include <Factory/ShaderFactory.hpp>
#include <Shaders/ApparatusPulseShader.hpp>
#include <Shaders/CircularDistortionShader.hpp>
#include <Shaders/CryptFloodShader.hpp>
#include <Shaders/DarkModeShader.hpp>
#include <Shaders/DizzyEchoShader.hpp>
#include <Shaders/DollyZoomShader.hpp>
#include <Shaders/DrippingBloodShader.hpp>
#include <Shaders/FloodWaterShader.hpp>
#include <Shaders/FumeShader.hpp>
#include <Shaders/MistShader.hpp>
#include <Shaders/NightStaticShader.hpp>
#include <Shaders/RedVignetteShader.hpp>
#include <Shaders/ScreenShudderShader.hpp>
#include <Shaders/TitleScreenShader.hpp>
#include <Shaders/TunnelVisionShader.hpp>
#include <Sprites/FloorMesh.hpp>
#include <Systems/ShaderSystem.hpp>

namespace Game::Factory::Shader
{

void add_title( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res )
{
  auto title_screen_shader = std::make_unique<Sprites::TitleScreenShader>( "res/shaders/Generic.vert", "res/shaders/TitleScreen.frag", display_res );
  title_screen_shader->set_tag( "TitleShader" );
  shader_sys.add( std::move( title_screen_shader ), Cmp::ZOrderValue( 20000.f ) );
}

void add_mist( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel )
{
  sf::Vector2u map_size_pixel_2u( map_size_pixel );
  auto mist_shader = std::make_unique<Sprites::MistShader>( "res/shaders/Generic.vert", "res/shaders/MistShader.frag",
                                                            map_size_pixel_2u.componentWiseMul( { 2, 2 } ) );
  mist_shader->set_tag( "MistShader" );
  shader_sys.add( std::move( mist_shader ), Cmp::ZOrderValue( 20000.f ) );
}

void add_water( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel )
{
  sf::Vector2u map_size_pixel_2u( map_size_pixel );
  auto water_shader = std::make_unique<Sprites::FloodWaterShader>( "res/shaders/Generic.vert", "res/shaders/FloodWater2.frag",
                                                                   map_size_pixel_2u.componentWiseMul( { 2, 2 } ) );
  water_shader->set_tag( "WaterShader" );
  shader_sys.add( std::move( water_shader ), Cmp::ZOrderValue( -20000.f ) );
}

void add_night_static( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel )
{
  sf::Vector2u map_size_pixel_2u( map_size_pixel );
  auto pulsing_shader = std::make_unique<Sprites::NightStaticShader>( "res/shaders/Generic.vert", "res/shaders/NightStatic.frag",
                                                                      map_size_pixel_2u.componentWiseMul( { 2, 2 } ) );
  pulsing_shader->set_tag( "NightStatic" );
  shader_sys.add( std::move( pulsing_shader ), Cmp::ZOrderValue( 40000.f ) );
}

void add_grave_damp( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel )
{
  sf::Vector2u map_size_pixel_2u( map_size_pixel );
  // mustard yellow over olive
  auto grave_damp_shader = std::make_unique<Sprites::FumeShader<Cmp::GraveDampCell>>(
      "res/shaders/Generic.vert",
      "res/shaders/Fume.frag",
      map_size_pixel_2u.componentWiseMul( { 2, 2 } ),
      Sprites::FumeShaderBase::Palette{
          .dark = { 0.45f, 0.40f, 0.08f },
          .mid = { 0.80f, 0.66f, 0.14f },
          .pale = { 0.93f, 0.86f, 0.45f },
          .max_alpha = 0.65f,
      }
  );
  grave_damp_shader->set_tag( "GraveDamp" );
  shader_sys.add( std::move( grave_damp_shader ), Cmp::ZOrderValue( 30000.f ) );
}

void add_steam_vapour( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel )
{
  sf::Vector2u map_size_pixel_2u( map_size_pixel );
  // white over cool grey
  auto steam_vapour_shader = std::make_unique<Sprites::FumeShader<Cmp::University::SteamVapourCell>>(
      "res/shaders/Generic.vert",
      "res/shaders/Fume.frag",
      map_size_pixel_2u.componentWiseMul( { 2, 2 } ),
      Sprites::FumeShaderBase::Palette{
          .dark = { 0.60f, 0.63f, 0.68f },
          .mid = { 0.85f, 0.87f, 0.90f },
          .pale = { 1.f, 1.f, 1.f },
          .max_alpha = 0.55f,
      }
  );
  steam_vapour_shader->set_tag( "SteamVapour" );
  shader_sys.add( std::move( steam_vapour_shader ), Cmp::ZOrderValue( 30000.f ) );
}

void add_crypt_flood( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel )
{
  sf::Vector2u map_size_pixel_2u( map_size_pixel );
  auto crypt_flood_shader = std::make_unique<Sprites::CryptFloodShader>( "res/shaders/Generic.vert", "res/shaders/CryptFlood.frag",
                                                                         map_size_pixel_2u.componentWiseMul( { 2, 2 } ) );
  crypt_flood_shader->set_tag( "CryptFlood" );
  shader_sys.add( std::move( crypt_flood_shader ), Cmp::ZOrderValue( Sprites::FloorMesh::kZOrder + 1.f ) );
}

void add_dark( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel )
{
  sf::Vector2u map_size_pixel_2u( map_size_pixel );
  auto dark_mode_shader = std::make_unique<Sprites::DarkModeShader>( "res/shaders/Generic.vert", "res/shaders/DarkMode.frag", map_size_pixel_2u );
  dark_mode_shader->set_tag( "DarkShader" );
  shader_sys.add( std::move( dark_mode_shader ), Cmp::ZOrderValue( 20000.f ) );
}

void add_curse( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel )
{
  sf::Vector2u map_size_pixel_2u( map_size_pixel );
  auto cursed_mode_shader = std::make_unique<Sprites::DrippingBloodShader>( "res/shaders/Generic.vert", "res/shaders/Generic.frag",
                                                                            map_size_pixel_2u );
  shader_sys.add( std::move( cursed_mode_shader ), Cmp::ZOrderValue( 20000.f ) );
}

void add_circular_distortion( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res )
{
  auto circular_distortion_shader = std::make_unique<Sprites::CircularDistortionShader>( "res/shaders/Generic.vert",
                                                                                         "res/shaders/CircularDistortion.frag", display_res );
  circular_distortion_shader->set_tag( "CircularDistortion" );
  shader_sys.add( std::move( circular_distortion_shader ), Cmp::ZOrderValue( 1000000.f ) );
}

void add_apparatus_pulse( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res )
{
  auto apparatus_pulse_shader = std::make_unique<Sprites::ApparatusPulseShader>(
      "res/shaders/Generic.vert",
      "res/shaders/ApparatusPulse.frag",
      display_res
  );
  apparatus_pulse_shader->set_tag( "ApparatusPulse" );
  shader_sys.add( std::move( apparatus_pulse_shader ), Cmp::ZOrderValue( 1250000.f ) );
}

void add_red_vignette( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res )
{
  auto red_vignette_shader = std::make_unique<Sprites::RedVignetteShader>( "res/shaders/Generic.vert", "res/shaders/RedVignette.frag", display_res );
  red_vignette_shader->set_tag( "RedVignette" );
  shader_sys.add( std::move( red_vignette_shader ), Cmp::ZOrderValue( 3000000.f ) );
}

void add_tunnel_vision( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res )
{
  auto tunnel_vision_shader = std::make_unique<Sprites::TunnelVisionShader>( "res/shaders/Generic.vert", "res/shaders/TunnelVision.frag",
                                                                             display_res );
  tunnel_vision_shader->set_tag( "TunnelVision" );
  shader_sys.add( std::move( tunnel_vision_shader ), Cmp::ZOrderValue( 2000000.f ) );
}

void add_dizzy_echo( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res )
{

  constexpr std::size_t frame_count = 4;
  constexpr float alpha_rolloff = 0.6f;
  constexpr sf::Time echo_delay = sf::milliseconds( 120 );
  constexpr float sway_radius = 40.f;
  constexpr float sway_frequency = 0.1f;
  constexpr float sway_ratio = 1.3f;
  auto dizzy_echo_shader = std::make_unique<Sprites::DizzyEchoShader>( "res/shaders/Generic.vert", "res/shaders/DizzyEcho.frag", display_res,
                                                                       frame_count, alpha_rolloff, echo_delay, sway_radius, sway_frequency,
                                                                       sway_ratio );

  dizzy_echo_shader->set_tag( "DizzyEcho" );
  shader_sys.add( std::move( dizzy_echo_shader ), Cmp::ZOrderValue( 30000.f ) );
}

void add_dolly_zoom( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res )
{

  constexpr float zoom_amount = 0.15f;
  constexpr float zoom_frequency = 0.15f;
  constexpr sf::Angle skew_amount = sf::degrees( 2.5f );
  constexpr float skew_frequency = 0.2f;
  auto dolly_zoom_shader = std::make_unique<Sprites::DollyZoomShader>( "res/shaders/Generic.vert", "res/shaders/DollyZoom.frag", display_res,
                                                                       zoom_amount, zoom_frequency, skew_amount, skew_frequency );

  dolly_zoom_shader->set_tag( "DollyZoom" );
  shader_sys.add( std::move( dolly_zoom_shader ), Cmp::ZOrderValue( 1500000.f ) );
}

void add_screen_shudder( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res )
{
  constexpr sf::Time duration = sf::seconds( 1.5f );
  constexpr float amplitude = 6.f;
  constexpr float frequency = 18.f;
  auto screen_shudder_shader = std::make_unique<Sprites::ScreenShudderShader>( "res/shaders/Generic.vert", "res/shaders/ScreenShudder.frag",
                                                                               display_res, duration, amplitude, frequency );

  screen_shudder_shader->set_tag( "ScreenShudder" );
  shader_sys.add( std::move( screen_shudder_shader ), Cmp::ZOrderValue( 1750000.f ) );
}
} // namespace Game::Factory::Shader