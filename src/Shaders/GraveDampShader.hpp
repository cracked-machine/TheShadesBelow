#ifndef SRC_SHADERS_GRAVEDAMPSHADER_HPP__
#define SRC_SHADERS_GRAVEDAMPSHADER_HPP__

#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Time.hpp>

#include <Shaders/BaseShaderSprite.hpp>

#include <cstdint>
#include <vector>

namespace Game::Sprites
{

//! @brief World-anchored overlay that draws GraveDamp (Cmp::GraveDampCell) as billowing mustard-yellow fumes. Each frame
//! the cells around the view are uploaded as a density texture of one texel per grid cell, sampled with linear
//! filtering so neighbouring cells blend into one cloud; the frag shader breaks it up with drifting noise. Inactive
//! (not drawn) while no GraveDamp is on screen.
class GraveDampShader : public BaseShaderSprite
{
public:
  //! @brief How long a new cell takes to thicken to full density.
  static constexpr sf::Time kFadeIn = sf::seconds( 0.5f );
  //! @brief How long before the end of its lifetime a cell starts to thin out.
  static constexpr sf::Time kFadeOut = sf::seconds( 4.f );

  //! @brief Construct a new GraveDamp Shader object and immediately run setup().
  //! @param vert_shader_path Path to the vertex shader file.
  //! @param frag_shader_path Path to the fragment shader file.
  //! @param texture_size Size of the backing render texture, in pixels.
  GraveDampShader( std::filesystem::path vert_shader_path, std::filesystem::path frag_shader_path, sf::Vector2u texture_size )
      : BaseShaderSprite( vert_shader_path, frag_shader_path, texture_size )
  {
    setup();
  }

  //! @brief Destroy the GraveDamp Shader object
  ~GraveDampShader() override = default;

  //! @brief Clear the render texture; the frag shader supplies every colour itself.
  void pre_setup_texture() override { m_render_texture.clear( sf::Color::Transparent ); }

  //! @brief No additional one-time shader configuration is required for this shader.
  void post_setup_shader() override {}

  //! @brief Upload the density of the GraveDamp cells around the view and refresh the view/time uniforms.
  //! @param reg The entt registry, used to source the GraveDamp cells.
  //! @param dt Frame delta.
  void update( entt::registry &reg, sf::Time dt ) override;

private:
  //! @brief One texel per grid cell around the view; alpha is the GraveDamp density of that cell. The shader keeps a
  //! pointer to it.
  sf::Texture m_density_texture;
  //! @brief RGBA pixels uploaded to m_density_texture, kept to avoid a reallocation every frame.
  std::vector<std::uint8_t> m_density_pixels;
};

} // namespace Game::Sprites

#endif // SRC_SHADERS_GRAVEDAMPSHADER_HPP__
