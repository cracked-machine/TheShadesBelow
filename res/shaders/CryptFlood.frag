#version 330

// CryptFlood: the Flooded crypt's water surface (see CryptFloodShader). Drawn above the floor and below every sprite:
// a clear, pale green over shallow water and a deeper, more opaque green over deep water, with drifting ripples,
// caustic glints and a light shelf line where shallow water drops into deep water. Whirlpools twist the surface around
// them and draw spiral foam arms around a dark funnel.

// elapsed time, seconds
uniform float time;
// screen dimensions
uniform vec2 resolution;
// world-space top-left and size of the current view
uniform vec2 view_top_left;
uniform vec2 view_size;

// one texel per grid cell, alpha = depth (0 = dry, ~0.5 = shallow, 1 = deep). Linear filtering blends neighbouring cells
uniform sampler2D depth_cells;
uniform ivec2 depth_origin; // grid cell of texel (0,0)
uniform ivec2 depth_size;   // in cells
uniform vec2 cell_px;       // world size of a grid cell

// whirlpools: xy = centre (world px), z = radius (px), w = phase 0..1 (varies the look; > 0.5 spins the other way).
// Always MAX_WHIRLPOOLS long; only the first whirlpool_count are real
const int MAX_WHIRLPOOLS = 16;
uniform vec4 whirlpools[MAX_WHIRLPOOLS];
uniform int whirlpool_count;

out vec4 out_color;

// shallow water: pale and clear, so the floor shows through
const vec3 SHALLOW_COLOR = vec3( 0.25, 0.55, 0.35 );
const float SHALLOW_ALPHA = 0.30;
// deep water: darker green, hides more of the floor
const vec3 DEEP_COLOR = vec3( 0.08, 0.34, 0.20 );
const float DEEP_ALPHA = 0.58;
// ripple glints and the shelf line
const vec3 GLINT_COLOR = vec3( 0.70, 0.95, 0.75 );
// how far, in world pixels, the ripples push the shallow/deep boundary around
const float SHORE_WOBBLE_PX = 5.0;
// how far past its radius a whirlpool twists the surrounding ripples
const float WHIRLPOOL_REACH = 1.7;
// spiral foam arms per whirlpool
const float WHIRLPOOL_ARMS = 3.0;

float hash( vec2 p )
{
  p = fract( p * vec2( 123.34, 456.21 ) );
  p += dot( p, p + 45.32 );
  return fract( p.x * p.y );
}

// smooth value noise, 0..1
float value_noise( vec2 p )
{
  vec2 i = floor( p );
  vec2 f = fract( p );
  vec2 u = f * f * ( 3.0 - 2.0 * f );
  float a = hash( i );
  float b = hash( i + vec2( 1.0, 0.0 ) );
  float c = hash( i + vec2( 0.0, 1.0 ) );
  float d = hash( i + vec2( 1.0, 1.0 ) );
  return mix( mix( a, b, u.x ), mix( c, d, u.x ), u.y );
}

// two octaves of value noise, 0..1
float fbm( vec2 p )
{
  float sum = 0.5 * value_noise( p );
  sum += 0.25 * value_noise( p * 2.03 + vec2( 17.0, 9.0 ) );
  return sum / 0.75;
}

vec2 convert_to_world_space( vec2 screen_coord )
{
  vec2 uv_coord = screen_coord / resolution;
  // flip the y-axis for SFML/OpenGL
  uv_coord.y = 1.0 - uv_coord.y;
  return view_top_left + uv_coord * view_size;
}

// depth at a world position: texel centres sit on cell centres, so the filter blends cell to cell
float depth_at( vec2 world )
{
  vec2 uv = ( world / cell_px - vec2( depth_origin ) ) / vec2( depth_size );
  return texture( depth_cells, uv ).a;
}

mat2 rotate( float a )
{
  float c = cos( a );
  float s = sin( a );
  return mat2( c, s, -s, c );
}

// +1 or -1: the way a whirlpool spins
float spin_of( vec4 w ) { return w.w > 0.5 ? -1.0 : 1.0; }

// twist the surface around each whirlpool, so the ripples and glints spiral into it
vec2 whirlpool_warp( vec2 world )
{
  vec2 warped = world;
  for ( int i = 0; i < MAX_WHIRLPOOLS; ++i )
  {
    if ( i >= whirlpool_count ) break;
    vec4 w = whirlpools[i];
    vec2 rel = warped - w.xy;
    float reach = w.z * WHIRLPOOL_REACH;
    float d = length( rel );
    if ( d >= reach ) continue;
    // 0 at the edge of its reach, 1 at the centre
    float pull = 1.0 - d / reach;
    pull *= pull;
    // wound tighter towards the centre, gently breathing; and drawn inwards
    float twist = spin_of( w ) * pull * ( 3.0 + 0.6 * sin( time * 1.3 + w.w * 6.283 ) );
    warped = w.xy + rotate( twist ) * rel * ( 1.0 - 0.35 * pull );
  }
  return warped;
}

// draw the whirlpools themselves over the water colour
void apply_whirlpools( vec2 world, inout vec3 color, inout float alpha )
{
  for ( int i = 0; i < MAX_WHIRLPOOLS; ++i )
  {
    if ( i >= whirlpool_count ) break;
    vec4 w = whirlpools[i];
    vec2 rel = world - w.xy;
    float d = length( rel );
    if ( d >= w.z ) continue;
    // 0 at the centre, 1 at the edge
    float u = d / w.z;
    float spin = spin_of( w );
    float angle = atan( rel.y, rel.x );

    // fades into the surrounding water at the edge
    float mask = 1.0 - smoothstep( 0.7, 1.0, u );

    // log spiral arms turning towards the centre, faster in the middle
    float arm_phase = WHIRLPOOL_ARMS * angle + spin * 5.0 * log( u + 0.05 ) + spin * time * ( 3.0 + 2.0 * w.w );
    float arm = smoothstep( 0.35, 0.95, sin( arm_phase ) );
    // no foam right at the funnel, where the water drops away
    float foam = arm * smoothstep( 0.12, 0.4, u ) * mask;

    // the funnel: dark, more opaque water at the centre
    float core = 1.0 - smoothstep( 0.0, 0.5, u );
    color = mix( color, DEEP_COLOR * 0.3, core * 0.85 * mask );
    alpha = mix( alpha, 0.85, core * 0.6 );

    // a darker trough between the arms, lighter foam along them
    color *= mix( 1.0, 0.8, ( 1.0 - arm ) * mask * ( 1.0 - core ) );
    color = mix( color, GLINT_COLOR, foam * 0.55 );
    alpha += foam * 0.2;

    // a thin bright rim where the surface tips over into the whirlpool
    float rim = exp( -pow( ( u - 0.82 ) / 0.08, 2.0 ) );
    color = mix( color, GLINT_COLOR, rim * 0.3 );
    alpha += rim * 0.1;
  }
}

void main()
{
  vec2 world = convert_to_world_space( gl_FragCoord.xy );
  vec2 surface = whirlpool_warp( world );

  // two ripple fields drifting against each other
  float ripple_a = fbm( surface * 0.06 + vec2( time * 0.35, time * 0.12 ) );
  float ripple_b = fbm( surface * 0.07 - vec2( time * 0.20, -time * 0.30 ) );

  float raw_depth = depth_at( world );
  if ( raw_depth <= 0.05 ) discard;

  // wobble the shallow/deep boundary with the ripples so the shore isn't a straight blur
  vec2 wobble = ( vec2( ripple_a, ripple_b ) - 0.5 ) * 2.0 * SHORE_WOBBLE_PX;
  float depth = depth_at( world + wobble );
  // 0 = shallow, 1 = deep
  float deep = smoothstep( 0.62, 0.88, depth );

  vec3 color = mix( SHALLOW_COLOR, DEEP_COLOR, deep );
  float alpha = mix( SHALLOW_ALPHA, DEEP_ALPHA, deep );

  // gentle swell: lighter and darker bands across the surface
  color *= 0.9 + 0.2 * ripple_a;

  // caustic glints: thin bright veins where the two ripple fields cross. Brighter in the shallows, where light reaches the floor
  float vein = 1.0 - smoothstep( 0.0, 0.05, abs( ripple_a - ripple_b ) );
  float glint = vein * mix( 0.35, 0.15, deep );
  color = mix( color, GLINT_COLOR, glint );
  alpha += glint * 0.25;

  // the shelf: a light line where the shallows drop into deep water
  float shelf = 1.0 - smoothstep( 0.0, 0.12, abs( deep - 0.5 ) );
  color = mix( color, GLINT_COLOR, shelf * 0.45 );
  alpha += shelf * 0.15;

  apply_whirlpools( world, color, alpha );

  // fade the water out at the edge of the map
  alpha *= smoothstep( 0.05, 0.35, raw_depth );

  out_color = vec4( color, clamp( alpha, 0.0, 0.85 ) );
}
