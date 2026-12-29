#ifndef SRC_SHADERS_APPARATUSPULSESHADER_HPP__
#define SRC_SHADERS_APPARATUSPULSESHADER_HPP__

#include <Shaders/BaseShaderSprite.hpp>

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/System/Vector3.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace Game::Sprites
{

//! @brief Full-screen post-process shader that tints the room of a warming up university apparatus
//!        (Cmp::University::Apparatus) in the already-rendered frame, as its apparatus.json "warmup" "tint" says: pulsing
//!        on a sine wave, softened towards the walls. See res/shaders/ApparatusPulse.frag.
//! @details Follows the warming up apparatus nearest the player, growing to the tint "strength" through the warmup.
//!          The strength eases in and out at the "fade_rate", so the tint fades out once the apparatus runs; once it
//!          has faded below the "off_strength" the pass is inactive, so it costs nothing.
//!          Drawn after every sprite, but it leaves the wall caps over the room untinted, so it looks drawn behind them.
//!          Registered by Factory::Shader::add_apparatus_pulse.
class ApparatusPulseShader : public BaseShaderSprite
{
public:
  //! @brief Construct a new Apparatus Pulse Shader object and immediately run setup().
  //! @param vert_shader_path Path to the vertex shader file.
  //! @param frag_shader_path Path to the fragment shader file.
  //! @param texture_size Size of the backing render texture, in pixels.
  ApparatusPulseShader( std::filesystem::path vert_shader_path, std::filesystem::path frag_shader_path, sf::Vector2u texture_size )
      : BaseShaderSprite( vert_shader_path, frag_shader_path, texture_size )
  {
    setup();
    active( false );
  }
  ~ApparatusPulseShader() override = default;

  //! @brief Clear the render texture to black before the current frame is captured into it.
  void pre_setup_texture() override { m_render_texture.clear( sf::Color::Black ); }

  //! @brief Bind the shader's `texture` uniform to whatever is currently bound (the captured frame).
  void post_setup_shader() override { m_shader.setUniform( "texture", sf::Shader::CurrentTexture ); }

  //! @brief Follow the warming up or running apparatus nearest the player, and refresh the uniforms.
  //! @param reg The entt registry, used to find the apparatus and the player.
  void update( entt::registry &reg, sf::Time dt ) override;

  //! @brief This shader samples the already-rendered frame rather than blending a self-contained texture.
  //! @return Always true; see IShaderSprite::is_post_process() for how this changes composite behaviour.
  [[nodiscard]] bool is_post_process() const override { return true; }

private:
  //! @brief The strength shown, eased towards the followed apparatus's (Utils::Maths::exp_decay), so the effect fades
  //!        in and out rather than snapping.
  float m_strength{ 0.f };
  //! @brief Pulses so far, accumulated from the pulse rate so a change of rate never jumps the pulse.
  float m_phase{ 0.f };
  //! @brief Mark the wall caps over the followed room in m_cap_texture and pass it to the shader, which leaves them
  //!        untinted: they are drawn in front of the pulse. As Sprites::NightStaticShader's blocker texture.
  void update_cap_texture( entt::registry &reg );

  //! @brief The followed apparatus's room interior, in grid cells. Kept once it stops, while the effect fades out.
  sf::IntRect m_room_cells{};
  //! @brief Per cell of m_room_cells: red is 255 where a wall cap is.
  sf::Texture m_cap_texture;
  //! @brief m_cap_texture's RGBA pixels, kept to save reallocating them every frame.
  std::vector<std::uint8_t> m_cap_pixels;
  //! @brief Height of the transparent strip at the top of a wall cap sprite, in world pixels. Read once.
  std::optional<float> m_cap_gap_px;
  //! @brief The followed apparatus's soft edge width, in world pixels. Kept once it stops, see m_room_cells.
  float m_edge_px{ 0.f };
  //! @brief The followed apparatus's tint colour, in [0, 1] per channel. Kept once it stops, see m_room_cells.
  sf::Vector3f m_colour{ 1.f, 0.f, 0.f };
  //! @brief The followed apparatus's pulse rate, in pulses per second. Kept once it stops, see m_room_cells.
  float m_pulse_hz{ 0.f };
  //! @brief The followed apparatus's share of the strength left at the bottom of each pulse. Kept once it stops, see
  //!        m_room_cells.
  float m_trough{ 0.f };
  //! @brief The followed apparatus's added-colour weight. Kept once it stops, see m_room_cells.
  float m_add_weight{ 0.5f };
  //! @brief The followed apparatus's pulse fade rate (e-foldings per second). Kept once it stops, see m_room_cells.
  float m_fade_rate{ 4.f };
  //! @brief The followed apparatus's strength below which a fading pulse stops. Kept once it stops, see m_room_cells.
  float m_off_strength{ 0.002f };
};

} // namespace Game::Sprites

#endif // SRC_SHADERS_APPARATUSPULSESHADER_HPP__
