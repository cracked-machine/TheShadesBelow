#version 330 compatibility

// Passes on the open lever route's glow strip (see RenderGameSystem, Sys::ProcGen::DoglegMarkerSystem::append_halo):
// each vertex's offset from the line, and its world position for the shimmer.

// Offset from the line, in px: the texture coordinates of the strip
out vec2 offset;
// World position, in px
out vec2 world_pos;

void main()
{
  gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
  offset = gl_MultiTexCoord0.xy;
  world_pos = gl_Vertex.xy;
  gl_FrontColor = gl_Color;
}
