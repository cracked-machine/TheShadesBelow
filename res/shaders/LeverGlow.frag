#version 330 compatibility

// The glow around the open lever route (Cmp::University::LeverPath::State::OPEN), in the route's colour (the vertex
// colour). Fades out with the distance from the line, with a shimmer running along it. Drawn with additive blending, so
// it brightens the floor; where the strips overlap at corners and junctions, they add up.

// How far the glow reaches from the line, in px
uniform float radius;
// Seconds since the game started, for the shimmer
uniform float time;

in vec2 offset;
in vec2 world_pos;

out vec4 out_color;

// Brightness on the line, as a share of the route's colour
const float STRENGTH = 0.8;
// Half the thickness of the line itself, in px (kLineThickness in UniversityLeverSystem.cpp). The glow leaves it
// alone, so the route's pieces look the same whichever is drawn first
const float LINE_HALF_WIDTH = 1.0;
// How sharply the glow falls off away from the line
const float FALLOFF = 4.0;
// How much the shimmer dims the glow at its darkest
const float SHIMMER_DEPTH = 0.35;
// Shimmer waves passing a point per second, and per px along the route
const float SHIMMER_SPEED = 2.5;
const float SHIMMER_SCALE = 0.08;

void main()
{
  float dist = length( offset );
  if ( dist < LINE_HALF_WIDTH ) discard;
  float d = clamp( dist / radius, 0.0, 1.0 );
  // a soft bell, pulled down to nothing at the strip's edge
  float glow = exp( -FALLOFF * d * d ) * ( 1.0 - d );
  float shimmer = 1.0 - SHIMMER_DEPTH * ( 0.5 + 0.5 * sin( ( time * SHIMMER_SPEED ) - ( ( world_pos.x + world_pos.y ) * SHIMMER_SCALE ) ) );
  out_color = vec4( gl_Color.rgb * glow * shimmer * STRENGTH, 1.0 );
}
