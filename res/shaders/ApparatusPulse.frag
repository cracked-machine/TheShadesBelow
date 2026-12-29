#version 330

// The already-rendered game frame (or the previous post-process pass's output, see
// RenderGameSystem::render_game), captured into the shader's render texture before this pass runs.
uniform sampler2D texture;
// screen dimensions
uniform vec2 resolution;
// world-space top-left and size of the current view
uniform vec2 view_top_left;
uniform vec2 view_size;
// the room's interior in world space: xy is its top-left, zw its size. See ApparatusPulseShader::update, which picks
// the warming up or running apparatus nearest the player.
uniform vec4 room_px;
// how far in from the room's edges the colour fades in, in world units: 0 is a hard edge
uniform float edge_px;
// the tint colour (apparatus.json "warmup" "tint" colour)
uniform vec3 colour;
// 0..1: how strong the effect is right now (ramps up through the warmup, fades out after)
uniform float strength;
// accumulated pulse phase, in pulses (whole numbers are the peak of a pulse). Accumulated on the CPU from the
// pulse rate, so a change of rate (warmup -> running) never jumps the pulse.
uniform float phase;
// 0..1: the share of the strength left at the bottom of each pulse (0 fades out completely)
uniform float trough;
// how much of the pulse colour is added on top (brightening, so it shows in the dark), as well as mixed in
uniform float add_weight;

// The wall caps over the room, which are drawn in front of the pulse: red > 0.5 marks a cell holding one
uniform sampler2D cap_cells;
uniform ivec2 cap_origin; // grid cell of texel (0,0)
uniform ivec2 cap_size;   // in cells; cells outside hold no cap
uniform vec2 cell_px;     // world size of a grid cell
uniform float cap_gap_px; // height of the transparent strip at the top of a cap, world units

out vec4 out_color;

const float TWO_PI = 6.28318530718;

// Whether a world position is on the visible part of a wall cap
bool on_cap( vec2 pos )
{
  ivec2 cell = ivec2( floor( pos / cell_px ) );
  ivec2 texel = cell - cap_origin;
  if ( any( lessThan( texel, ivec2( 0 ) ) ) || any( greaterThanEqual( texel, cap_size ) ) ) return false;
  return texelFetch( cap_cells, texel, 0 ).r > 0.5 && pos.y - float( cell.y ) * cell_px.y >= cap_gap_px;
}

void main()
{
  vec2 uv = gl_FragCoord.xy / resolution;
  vec4 color = texture2D( texture, uv );

  // world position, y flipped for SFML/OpenGL
  vec2 pos = view_top_left + vec2( uv.x, 1.0 - uv.y ) * view_size;

  // distance in from the nearest room edge: negative outside the room
  vec2 from_min = pos - room_px.xy;
  vec2 from_max = room_px.xy + room_px.zw - pos;
  float inside = min( min( from_min.x, from_min.y ), min( from_max.x, from_max.y ) );
  if ( inside <= 0.0 || strength <= 0.0 || on_cap( pos ) )
  {
    out_color = color;
    return;
  }
  float edge = edge_px > 0.0 ? smoothstep( 0.0, edge_px, inside ) : 1.0;

  // sine pulse: 1 at each whole phase, the trough halfway between
  float wave = 0.5 + 0.5 * cos( TWO_PI * phase );
  float pulse = mix( trough, 1.0, wave );
  float amount = clamp( strength * edge * pulse, 0.0, 1.0 );

  color.rgb = mix( color.rgb, colour, amount ) + colour * amount * add_weight;
  out_color = vec4( clamp( color.rgb, 0.0, 1.0 ), color.a );
}
