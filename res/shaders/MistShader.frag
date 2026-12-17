#version 330

uniform sampler2D tex;
uniform float time;
uniform float alpha;
uniform vec2 resolution;
uniform vec2 viewTopLeft; // world-space top-left of the current view
uniform vec2 viewSize;    // world-space size of the current view

out vec4 outColor;

// Integer hash: exact for integer lattice coords at any magnitude. The classic fract(sin(...)) hash
// loses precision once the lattice coords reach the thousands, producing blocky repeated cells.
float hash( vec2 p )
{
  uvec2 q = uvec2( ivec2( p ) ) * uvec2( 1597334673u, 3812015801u );
  uint n = ( q.x ^ q.y ) * 1597334673u;
  return float( n ) * ( 1.0 / 4294967295.0 );
}

float noise( vec2 p )
{
  vec2 i = floor( p );
  vec2 f = fract( p );

  f = f * f * ( 3.0 - 2.0 * f );

  float a = hash( i );
  float b = hash( i + vec2( 1.0, 0.0 ) );
  float c = hash( i + vec2( 0.0, 1.0 ) );
  float d = hash( i + vec2( 1.0, 1.0 ) );

  return mix( mix( a, b, f.x ), mix( c, d, f.x ), f.y );
}

// Fractal Brownian Motion for cloud-like appearance
float fbm( vec2 p )
{
  float value = 0.0;
  float amplitude = 0.5;
  // rotate + shift each octave so the value-noise lattices don't all line up with the screen axes
  const mat2 rot = mat2( 0.8, 0.6, -0.6, 0.8 );

  for ( int i = 0; i < 5; i++ )
  {
    value += amplitude * noise( p );
    amplitude *= 0.5;
    p = rot * p * 2.0 + vec2( 17.0, 9.2 );
  }

  return value;
}

void main()
{
  // Convert screen pixel to world position
  vec2 normalizedScreen = gl_FragCoord.xy / resolution;
  // Flip Y because gl_FragCoord Y is bottom-up, but world Y is top-down
  normalizedScreen.y = 1.0 - normalizedScreen.y;
  vec2 worldPos = viewTopLeft + normalizedScreen * viewSize;

  // Use world position for noise so mist is anchored to the world
  vec2 mistCoord = worldPos * 0.01; // scale factor (higher = zoom out, lower = zoom in)
  mistCoord.x -= time * 0.05;
  mistCoord.y += time * 0.008;

  vec2 rippleCoord = vec2( mistCoord.x * 1.5, mistCoord.y );

  float cloud1 = fbm( rippleCoord );
  float cloud2 = fbm( rippleCoord * 1.3 + vec2( 50.0, 25.0 ) );
  float detail = fbm( rippleCoord * 3.0 + vec2( 100.0, 50.0 ) );

  float cloudBase = cloud1 * 0.5 + cloud2 * 0.3 + detail * 0.2;
  float cloudDensity = smoothstep( 0.42, 0.58, cloudBase );
  cloudDensity *= smoothstep( 0.45, 0.55, cloud2 );
  cloudDensity = pow( cloudDensity, 1.5 );

  outColor = vec4( vec3( 0.95, 0.96, 0.98 ), cloudDensity * 0.65 * alpha );
}