#version 330 compatibility

// Sinks a world sprite into the Flooded crypt's water (see RenderGameSystem::draw_animated_sprite). Below a gently
// rippling waterline the sprite is tinted toward the water's green and faded, so the water surface drawn beneath it
// (CryptFlood.frag) shows through; a light ripple line marks the waterline. The deeper the water, the higher the
// waterline and the stronger the effect. Obstacles use a fixed, low waterline and no fade. The vertex colour is applied
// last, so Cmp::AbsoluteTint and Cmp::AbsoluteAlpha still apply.

// The sprite sheet texture
uniform sampler2D texture;
// world y of the waterline, in pixels: everything below it (greater y) is under water
uniform float waterline_y;
// the water's colour
uniform vec3 water_color;
// 0..1: how far the submerged part is tinted toward water_color
uniform float tint_strength;
// 0..1: how much of the submerged part's opacity is lost, deepest at the bottom of the sprite
uniform float fade_strength;
// elapsed time, seconds, for the ripple
uniform float time;
// how fast the waterline ripples, radians per second
uniform float ripple_speed;
// how far, in world pixels, the waterline rises and falls along the sprite
uniform float ripple_height_px;

in vec2 world_pos;
out vec4 out_color;

const vec3 RIPPLE_COLOR = vec3( 0.75, 0.95, 0.80 );
// how far below the waterline, in world pixels, the fade reaches full strength
const float FADE_DEPTH_PX = 6.0;

void main()
{
  vec4 texel = texture2D( texture, gl_TexCoord[0].xy );

  float line = waterline_y + sin( world_pos.x * 0.6 + time * ripple_speed ) * ripple_height_px;
  // 1 under water, 0 above, with a half-pixel blend
  float under = smoothstep( line - 0.5, line + 0.5, world_pos.y );
  // 0 at the waterline, 1 well below it
  float sunk = clamp( ( world_pos.y - line ) / FADE_DEPTH_PX, 0.0, 1.0 );

  vec3 rgb = mix( texel.rgb, water_color, tint_strength * under );
  float alpha = texel.a * ( 1.0 - fade_strength * under * ( 0.5 + 0.5 * sunk ) );

  // a thin light ripple where the waterline crosses the sprite
  float rim = ( 1.0 - smoothstep( 0.0, 1.0, abs( world_pos.y - line ) ) ) * step( 0.01, texel.a );
  rgb = mix( rgb, RIPPLE_COLOR, rim * 0.5 );
  alpha = max( alpha, texel.a * rim * 0.8 );

  out_color = vec4( rgb, alpha ) * gl_Color;
}
