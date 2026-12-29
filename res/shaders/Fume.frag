#version 330

// Fumes: billowing fumes over the grid cells of a fume cloud, in the palette its FumeShader gives: mustard-yellow
// GraveDamp, white steam vapour.

// elapsed time, seconds
uniform float time;
// screen dimensions
uniform vec2 resolution;
// world-space top-left and size of the current view
uniform vec2 view_top_left;
uniform vec2 view_size;

// one texel per grid cell, alpha = fume density (0..1). Linear filtering blends neighbouring cells
uniform sampler2D density_cells;
uniform ivec2 density_origin; // grid cell of texel (0,0)
uniform ivec2 density_size;   // in cells
uniform vec2 cell_px;         // world size of a grid cell

out vec4 out_color;

// palette: the noise mixes between dark and mid, with pale wisps on the thickest crests
uniform vec3 dark_colour;
uniform vec3 mid_colour;
uniform vec3 pale_colour;
// opacity of the thickest fumes
uniform float max_alpha;

// how far, in world pixels, the noise pushes the cloud's edge around
const float EDGE_WOBBLE_PX = 10.0;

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

// three octaves of value noise, 0..1
float fbm( vec2 p )
{
  float sum = 0.0;
  float amp = 0.5;
  for ( int i = 0; i < 3; i++ )
  {
    sum += amp * value_noise( p );
    p = p * 2.03 + vec2( 17.0, 9.0 );
    amp *= 0.5;
  }
  return sum / 0.875;
}

vec2 convert_to_world_space( vec2 screen_coord )
{
  vec2 uv_coord = screen_coord / resolution;
  // flip the y-axis for SFML/OpenGL
  uv_coord.y = 1.0 - uv_coord.y;
  return view_top_left + uv_coord * view_size;
}

// density at a world position: texel centres sit on cell centres, so the filter blends cell to cell
float density_at( vec2 world )
{
  vec2 uv = ( world / cell_px - vec2( density_origin ) ) / vec2( density_size );
  return texture( density_cells, uv ).a;
}

void main()
{
  vec2 world = convert_to_world_space( gl_FragCoord.xy );

  // slow drift in two directions so the fumes roll rather than slide
  float billow = fbm( world * 0.018 + vec2( time * 0.12, -time * 0.07 ) );
  float swirl = fbm( world * 0.041 - vec2( time * 0.18, time * 0.05 ) + billow );

  // wobble the edge of the cloud with the noise
  vec2 wobble = ( vec2( billow, swirl ) - 0.5 ) * 2.0 * EDGE_WOBBLE_PX;
  float density = density_at( world + wobble );
  if ( density <= 0.001 ) discard;

  float gas = smoothstep( 0.1, 0.85, density * ( 0.5 + 0.9 * billow ) );
  vec3 color = mix( dark_colour, mid_colour, smoothstep( 0.25, 0.75, swirl ) );
  // pale wisps on the thickest crests
  color = mix( color, pale_colour, smoothstep( 0.7, 0.95, billow * density ) * 0.5 );

  out_color = vec4( color, gas * max_alpha );
}
