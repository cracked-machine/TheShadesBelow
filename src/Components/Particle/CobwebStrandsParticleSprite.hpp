#ifndef SRC_COMPONENTS_PARTICLE_COBWEBSTRANDSPARTICLESPRITE_HPP__
#define SRC_COMPONENTS_PARTICLE_COBWEBSTRANDSPARTICLESPRITE_HPP__

#include <Components/Particle/SpriteBase.hpp>
#include <SFML/Graphics/BlendMode.hpp>

namespace Game::Cmp::Particle
{

//! @brief Implementation detail — do not use externally
namespace detail
{
//! @brief Individual torn strand of a destroyed cobweb, drawn as a 1 pixel line.
struct CobwebStrandParticle : public Cmp::Particle::ParticleBase
{
  //! @brief Add some variation to colour of each particle
  int m_color_variation = 0;

  //! @brief This particle's own randomly-assigned lifetime at spawn, captured so speed falloff can
  //!        ease out relative to it rather than the sprite-wide max lifetime
  sf::Time m_initial_lifetime;

  //! @brief Running phase (radians) for the vertical bounce oscillation. Advanced each frame by the
  //!        current bounce frequency, so the frequency can ramp up smoothly over the particle's lifetime
  float m_bounce_phase = 0.f;

  //! @brief Fixed rotation of the drawn line about its own centre, randomized once on emit()
  sf::Angle m_rotation;

private:
  //! @brief Rolls a new rotation, colour and bounce phase and launches the particle on (re)emission.
  void emit() override;
};
} // namespace detail

//! @brief Particle sprite for the torn strands played when a cobweb is destroyed: a burst that bounces and settles,
//! each strand drawn as a 1 pixel line.
class CobwebStrandsParticleSprite : public SpriteBase<detail::CobwebStrandParticle>
{
public:
  //! @brief Construct a new Cobweb Strands Particle Sprite object
  //! @param count Number of particles in this sprite
  CobwebStrandsParticleSprite( size_t count );

  //! @brief Advances the strands simulation by one frame (bounce, speed falloff).
  //! @param dt Time elapsed since the last frame.
  void simulate( sf::Time dt ) override;

  //! @brief Draws each particle as a 1 pixel line, `2 * m_size` long, at its random rotation.
  //! @param target Render target to draw to.
  //! @param states Render states (transform/blend mode) to draw with.
  void draw( sf::RenderTarget &target, sf::RenderStates states ) const override;
};

} // namespace Game::Cmp::Particle

#endif // SRC_COMPONENTS_PARTICLE_COBWEBSTRANDSPARTICLESPRITE_HPP__
