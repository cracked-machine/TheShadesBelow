#ifndef SRC_SHADERS_NIGHTSTATICSHADER_HPP__
#define SRC_SHADERS_NIGHTSTATICSHADER_HPP__

#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Time.hpp>

#include <PathFinding/SmartPointers.hpp>
#include <Shaders/BaseShaderSprite.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace Game::Sprites
{

//! @brief Full-screen overlay shader that darkens the scene except for circles of light around
//! torches/lava pits and Watchman searchlight cones, scaled by the player's fear level.
class NightStaticShader : public BaseShaderSprite
{
public:
  //! @brief Construct a new Night Static Shader object and immediately run setup().
  //! @param vert_shader_path Path to the vertex shader file.
  //! @param frag_shader_path Path to the fragment shader file.
  //! @param texture_size Size of the backing render texture, in pixels.
  NightStaticShader( std::filesystem::path vert_shader_path, std::filesystem::path frag_shader_path, sf::Vector2u texture_size )
      : BaseShaderSprite( vert_shader_path, frag_shader_path, texture_size )
  {
    setup();
  }
  //! @brief Destroy the Night Static Shader object
  ~NightStaticShader() override = default;

  //! @brief Clear the render texture with the shader's base color.
  void pre_setup_texture() override
  {
    m_render_texture.clear( sf::Color( 16, 32, 32 ) );
    // std::ignore = m_texture.resize(texture_size);
  }

  //! @brief Set the fixed `resolution` uniform to the render texture size.
  void post_setup_shader() override
  {
    m_shader.setUniform( "resolution", sf::Vector2f{ m_render_texture.getSize() } );
  }

  //! @brief Refresh the torch positions, Watchman searchlight cones, view bounds and fear-level
  //! uniforms each frame.
  //! @param reg The entt registry, used to source torch/torch particles, Watchman searchlights and player state.
  void update( entt::registry &reg, sf::Time dt ) override;

  //! @brief The static keeps animating while gameplay is paused; frozen it looks wrong.
  [[nodiscard]] bool runs_while_paused() const override
  {
    return true;
  }

  //! @brief Set how opaque the darkness is outside the light sources.
  //! @param blackout 0 = normal night, 1 = fully opaque; torches and other lights still cut through.
  void set_blackout( float blackout )
  {
    m_blackout = blackout;
  }

  //! @brief How opaque the darkness is outside the light sources, see set_blackout().
  //! @return 0 = normal night, 1 = fully opaque.
  [[nodiscard]] float get_blackout() const
  {
    return m_blackout;
  }

  //! @brief Set the university building grid, so searchlights in hidden rooms are dimmed with the visibility mask. Kept
  //! as a weak pointer: the scene owns it. Without one, searchlights aren't dimmed by the university mask.
  void set_building_grid( const PathFinding::SpatialHashGridSharedPtr &building_sm )
  {
    m_building_sm = building_sm;
  }

private:
  //! @brief Upload the walls (red) and wall caps (green) around the view as a texture of one texel per grid cell, so the frag shader can stop the
  //! Watchman searchlight beams at them, and set the uniforms that go with it.
  //! @param reg The entt registry, used to source the walls.
  //! @param view_bounds World-space bounds of the current view.
  //! @param cone_length Reach of the beams; walls this far outside the view still cast shadows into it.
  void update_blocker_texture( entt::registry &reg, const sf::FloatRect &view_bounds, float cone_length );

  //! @brief The university building grid, see set_building_grid().
  PathFinding::SpatialHashGridWeakPtr m_building_sm;
  //! @brief The walls around the view, see update_blocker_texture(). The shader keeps a pointer to it.
  sf::Texture m_blocker_texture;
  //! @brief RGBA pixels uploaded to m_blocker_texture, kept to avoid a reallocation every frame.
  std::vector<std::uint8_t> m_blocker_pixels;
  //! @brief Height in pixels of the transparent strip at the top of the village wall cap sprite; unset until first use.
  std::optional<float> m_cap_gap;
  //! @brief As m_cap_gap, for the university wall cap sprite (used while the scene has university wall caps).
  std::optional<float> m_university_cap_gap;

  //! @brief Darkness opacity outside the lights, see set_blackout(). 0 leaves every scene's night as normal.
  float m_blackout{ 0.f };

  //! @brief Time the player has held a usable ElderFlute, capped at the fade-in duration. Drives the ghost grave light fade-in.
  sf::Time m_ghost_grave_fade{ sf::Time::Zero };
};

} // namespace Game::Sprites

#endif // SRC_SHADERS_NIGHTSTATICSHADER_HPP__
