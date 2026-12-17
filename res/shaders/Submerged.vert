#version 330 compatibility

// Generic.vert, plus the world position of each vertex for Submerged.frag's waterline. SFML puts the sprite's
// transform in the modelview matrix and the view in the projection, so modelview * vertex is in world pixels.

out vec2 world_pos;

void main()
{
  gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
  gl_TexCoord[0] = gl_TextureMatrix[0] * gl_MultiTexCoord0;
  gl_FrontColor = gl_Color;
  world_pos = ( gl_ModelViewMatrix * gl_Vertex ).xy;
}
