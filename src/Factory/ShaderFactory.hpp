#ifndef SRC_FACTORY_SHADERFACTORY_HPP__
#define SRC_FACTORY_SHADERFACTORY_HPP__

// clang-format off
namespace Game::Cmp::Persist { class DisplayResolution; }
namespace Game::Sys { class ShaderSystem; }
// clang-format on


namespace Game::Factory::Shader
{

//! @brief Register the title screen shader.
//! @param shader_sys
//! @param display_res
void add_title( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res );

//! @brief Register the mist overlay shader, sized to double the map's pixel bounds.
//! @param shader_sys
//! @param map_size_pixel
void add_mist( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel );

//! @brief Register the flood water shader, sized to double the map's pixel bounds.
//! @param shader_sys
//! @param map_size_pixel
void add_water( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel );

//! @brief Register the night static/pulsing overlay shader.
//! @param shader_sys
//! @param map_size_pixel
void add_night_static( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel );

//! @brief Register the GraveDamp fumes overlay shader: a Sprites::FumeShader drawing the Cmp::GraveDampCell fumes mustard
//! yellow. Its z-order sits above the world sprites but below add_night_static's, so the night tints the fumes.
//! @param shader_sys
//! @param map_size_pixel
void add_grave_damp( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel );

//! @brief Register the steam vapour overlay shader: a Sprites::FumeShader drawing the Cmp::University::SteamVapourCell
//! fumes white. Same z-order as add_grave_damp's.
//! @param shader_sys
//! @param map_size_pixel
void add_steam_vapour( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel );

//! @brief Register the Flooded crypt's water surface shader (see Sprites::CryptFloodShader). Its z-order sits just
//! above the floor and below every sprite, so sprites stand in the water. It stays inactive unless the scene has a
//! Cmp::Crypt::FloodMap.
//! @param shader_sys
//! @param map_size_pixel
void add_crypt_flood( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel );

//! @brief Register the dark mode overlay shader.
//! @param shader_sys
//! @param map_size_pixel
void add_dark( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel );

//! @brief Register the curse (dripping blood) overlay shader.
//! @param shader_sys
//! @param map_size_pixel
void add_curse( Sys::ShaderSystem &shader_sys, sf::Vector2f map_size_pixel );

//! @brief Register the circular distortion full-screen post-process shader, sized to the display
//! resolution. Its intensity is driven each frame by the player's hallucinogen toxicity stat; see
//! Sprites::CircluarDistortionShader::update. Registered via ShaderSystem::add_post_process so it is
//! composited as a final pass rather than drawn inline in the world z-order queue.
//! @param shader_sys
//! @param display_res
void add_circular_distortion( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res );

//! @brief Register the university apparatus pulse full-screen post-process shader, sized to the display resolution.
//! Its z-order sits above add_night_static's, so the pulse shows through the darkness, and between
//! add_circular_distortion's and add_dolly_zoom's. It follows the warming up or running apparatus nearest the player and
//! is inactive while none is; see Sprites::ApparatusPulseShader::update.
//! @param shader_sys
//! @param display_res
void add_apparatus_pulse( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res );

//! @brief Register the red vignette full-screen post-process shader, sized to the display resolution. Its z-order
//! sits just above add_circular_distortion's, so RenderGameSystem chains it after the distortion pass.
//! Its intensity is driven each frame by the player's hallucinogen toxicity stat; see
//! Sprites::RedVignetteShader::update.
//! @param shader_sys
//! @param display_res
void add_red_vignette( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res );

//! @brief Register the tunnel vision full-screen post-process shader, sized to the display resolution. Its z-order
//! sits just above add_red_vignette's, so RenderGameSystem chains it last. The aperture around the player
//! constricts with the player's tachycardia/bradycardia toxicity stat; see Sprites::TunnelVisionShader::update.
//! @param shader_sys
//! @param display_res
void add_tunnel_vision( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res );

//! @brief Register the dizzy echo overlay shader, sized to the display resolution. It leaves echoes of the player,
//! NPC and world item sprites behind them; its z-order sits above the world sprites but below add_night_static's,
//! so the echoes are darkened by the night like the sprites they trail. The echoes strengthen with the player's
//! vertigo toxicity stat; see Sprites::DizzyEchoShader::update.
//! @param shader_sys
//! @param display_res
void add_dizzy_echo( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res );

//! @brief Register the dolly zoom full-screen post-process shader, sized to the display resolution. Its z-order
//! sits between add_circular_distortion's and add_tunnel_vision's, so the zoom includes the distortion but the
//! tunnel vision aperture and red vignette stay put. The zoom strengthens with the player's vertigo toxicity
//! stat; see Sprites::DollyZoomShader::update.
//! @param shader_sys
//! @param display_res
void add_dolly_zoom( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res );

//! @brief Register the screen shudder full-screen post-process shader, sized to the display resolution. It shakes the
//! frame like a heavy door grinding open. It is registered idle (inactive, so it costs nothing) and only runs once
//! triggered, for a caller-supplied duration; see Sprites::ScreenShudderShader::trigger. Its z-order sits between
//! add_dolly_zoom's and add_tunnel_vision's, so the world shakes but the tunnel vision aperture and red vignette
//! stay put. Look it up with Sys::ShaderSystem::find using the "ScreenShudder" tag.
//! @param shader_sys
//! @param display_res
void add_screen_shudder( Sys::ShaderSystem &shader_sys, const Cmp::Persist::DisplayResolution &display_res );

} // namespace Game::Factory::Shader

#endif // SRC_FACTORY_SHADERFACTORY_HPP__
