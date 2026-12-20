#ifndef SRC_SHADERS_CRYPTFLOODSHADER_HPP__
#define SRC_SHADERS_CRYPTFLOODSHADER_HPP__

#include <SFML/Graphics/Glsl.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Time.hpp>

#include <Shaders/BaseShaderSprite.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Game::Sprites
{

//! @brief World-anchored overlay that draws the Flooded crypt's water (Cmp::Crypt::FloodMap) as a transparent green
//! surface: pale and clear over shallow water, deeper green and more opaque over deep water, with drifting ripples
//! and a light shelf line where the two meet. Drawn just above the floor and below every sprite, so sprites stand
//! in it (RenderGameSystem sinks them into it by depth). Each frame the depths around the view are uploaded as a
//! texture of one texel per grid cell, linearly filtered so the depths blend. Also draws the crypt's whirlpools
//! (Cmp::Crypt::Whirlpool) entirely in the shader: the surface twists around each one, with spiral foam arms and a dark
//! funnel at the centre. Inactive (not drawn) while the scene has no FloodMap.
class CryptFloodShader : public BaseShaderSprite
{
public:
  //! @brief Construct a new Crypt Flood Shader object and immediately run setup().
  //! @param vert_shader_path Path to the vertex shader file.
  //! @param frag_shader_path Path to the fragment shader file.
  //! @param texture_size Size of the backing render texture, in pixels.
  CryptFloodShader( std::filesystem::path vert_shader_path, std::filesystem::path frag_shader_path, sf::Vector2u texture_size )
      : BaseShaderSprite( vert_shader_path, frag_shader_path, texture_size )
  {
    setup();
  }

  //! @brief Destroy the Crypt Flood Shader object
  ~CryptFloodShader() override = default;

  //! @brief Clear the render texture; the frag shader supplies every colour itself.
  void pre_setup_texture() override { m_render_texture.clear( sf::Color::Transparent ); }

  //! @brief No additional one-time shader configuration is required for this shader.
  void post_setup_shader() override {}

  //! @brief Upload the flood depths around the view and refresh the view/time uniforms.
  //! @param reg The entt registry, used to source the Cmp::Crypt::FloodMap.
  //! @param dt Frame delta.
  void update( entt::registry &reg, sf::Time dt ) override;

  //! @brief The water keeps rippling while the game is paused.
  [[nodiscard]] bool runs_while_paused() const override { return true; }

  //! @brief Most whirlpools drawn at once; matches MAX_WHIRLPOOLS in CryptFlood.frag and covers
  //! Cmp::Persist::WhirlpoolMaxCount's maximum.
  static constexpr std::size_t kMaxWhirlpools{ 16 };

private:
  //! @brief Per whirlpool: centre x, y (px), radius (px), phase (0..1). Always kMaxWhirlpools long; kept to avoid a
  //! reallocation every frame.
  std::vector<sf::Glsl::Vec4> m_whirlpools;
  //! @brief One texel per grid cell around the view; alpha is the cell's depth (shallow = 128, deep = 255, dry = 0).
  //! The shader keeps a pointer to it.
  sf::Texture m_depth_texture;
  //! @brief RGBA pixels uploaded to m_depth_texture, kept to avoid a reallocation every frame.
  std::vector<std::uint8_t> m_depth_pixels;
};

} // namespace Game::Sprites

#endif // SRC_SHADERS_CRYPTFLOODSHADER_HPP__
