#ifndef SRC_SHADERS_FUMESHADER_HPP__
#define SRC_SHADERS_FUMESHADER_HPP__

#include <SFML/Graphics/Glsl.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Time.hpp>

#include <Shaders/BaseShaderSprite.hpp>

#include <cstdint>
#include <utility>
#include <vector>

// clang-format off
namespace Game::Cmp { struct GraveDampCell; }
namespace Game::Cmp::University { struct SteamVapourCell; }
// clang-format on

namespace Game::Sprites
{

//! @brief What every Sprites::FumeShader shares, whatever its fume type: the fade timings and colour palette.
class FumeShaderBase : public BaseShaderSprite
{
public:
  //! @brief How long a new cell takes to thicken to full density.
  static constexpr sf::Time kFadeIn = sf::seconds( 0.5f );
  //! @brief How long before the end of its lifetime a cell starts to thin out.
  static constexpr sf::Time kFadeOut = sf::seconds( 4.f );

  //! @brief The fumes' colours: the noise mixes between dark and mid, with pale wisps on the thickest crests.
  struct Palette
  {
    sf::Glsl::Vec3 dark;
    sf::Glsl::Vec3 mid;
    sf::Glsl::Vec3 pale;
    //! @brief Opacity of the thickest fumes, in [0, 1].
    float max_alpha{ 0.65f };
  };

  //! @brief Construct the shader and immediately run setup().
  //! @param vert_shader_path Path to the vertex shader file.
  //! @param frag_shader_path Path to the fragment shader file.
  //! @param texture_size Size of the backing render texture, in pixels.
  //! @param palette Its colours.
  FumeShaderBase( std::filesystem::path vert_shader_path, std::filesystem::path frag_shader_path, sf::Vector2u texture_size, Palette palette )
      : BaseShaderSprite( std::move( vert_shader_path ), std::move( frag_shader_path ), texture_size ),
        m_palette( palette )
  {
    setup();
  }

  //! @brief Clear the render texture; the frag shader supplies every colour itself.
  void pre_setup_texture() override
  {
    m_render_texture.clear( sf::Color::Transparent );
  }

  //! @brief No additional one-time shader configuration is required for this shader.
  void post_setup_shader() override {}

protected:
  //! @brief See Palette.
  Palette m_palette;
  //! @brief One texel per grid cell around the view; alpha is the fume density of that cell. The shader keeps a pointer
  //! to it.
  sf::Texture m_density_texture;
  //! @brief RGBA pixels uploaded to m_density_texture, kept to avoid a reallocation every frame.
  std::vector<std::uint8_t> m_density_pixels;
};

//! @brief World-anchored overlay that draws the fume cells (Cmp::FumeCell) marked FumeType as billowing fumes in its
//! palette. Each frame the cells around the view are uploaded as a density texture of one texel per grid cell, sampled
//! with linear filtering so neighbouring cells blend into one cloud; the frag shader breaks it up with drifting noise.
//! Inactive (not drawn) while none of its fumes are on screen.
//! @tparam FumeType Cmp::GraveDampCell or Cmp::University::SteamVapourCell: explicitly instantiated for both in the cpp.
template <typename FumeType>
class FumeShader : public FumeShaderBase
{
public:
  using FumeShaderBase::FumeShaderBase;

  //! @brief Upload the density of the FumeType cells around the view and refresh the view/time/palette uniforms.
  //! @param reg The entt registry, used to source the fume cells.
  //! @param dt Frame delta.
  void update( entt::registry &reg, sf::Time dt ) override;
};

extern template class FumeShader<Cmp::GraveDampCell>;
extern template class FumeShader<Cmp::University::SteamVapourCell>;

} // namespace Game::Sprites

#endif // SRC_SHADERS_FUMESHADER_HPP__
