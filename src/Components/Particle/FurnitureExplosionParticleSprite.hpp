#ifndef SRC_COMPONENTS_PARTICLE_FurnitureExplosionParticleSprite_HPP__
#define SRC_COMPONENTS_PARTICLE_FurnitureExplosionParticleSprite_HPP__

#include <Components/Particle/SpriteBase.hpp>
#include <SFML/Graphics/BlendMode.hpp>
#include <SFML/Graphics/Color.hpp>

#include <array>
#include <string_view>

namespace Game::Cmp::Particle
{

//! @brief Implementation detail — do not use externally
namespace detail
{
//! @brief Individual shard of a piece of furniture destroyed by lightning, drawn as a jittered irregular polygon.
struct FurnitureExplosionParticle : public Cmp::Particle::ParticleBase
{
  //! @brief Add some variation to colour of each particle
  int m_color_variation = 0;

  //! @brief This particle's own randomly-assigned lifetime at spawn, captured so speed falloff can
  //!        ease out relative to it rather than the sprite-wide max lifetime
  sf::Time m_initial_lifetime;

  //! @brief Number of vertices in this particle's polygon (excluding the centre)
  static constexpr int kVertexCount = 5;

  //! @brief Per-particle jittered vertex angles, randomized on emit() to give each particle an irregular polygon shape
  std::array<float, kVertexCount> m_vertex_angles{};

  //! @brief Running phase (radians) for the vertical bounce oscillation. Advanced each frame by the
  //!        current bounce frequency rather than derived from elapsed time directly, so the frequency
  //!        can ramp up smoothly over the particle's lifetime without a discontinuity in the wave
  float m_bounce_phase = 0.f;

private:
  //! @brief Rolls new vertex-angle jitter and launches the particle on (re)emission.
  void emit() override;
};
} // namespace detail

//! @brief Particle sprite for the shards thrown out when lightning destroys a piece of furniture, e.g. a university
//!        desk (see Sys::UniversityApparatusSystem). Shaped and moving like Cmp::Particle::LightningRodParticleSprite,
//!        but coloured by its creator. The shards damage the player (Sys::PlayerSystem::check_burning_particle_collision())
//!        and NPCs (Sys::NpcSystem::check_burning_particle_collision()) on contact.
class FurnitureExplosionParticleSprite : public SpriteBase<detail::FurnitureExplosionParticle>
{
public:
  //! @brief Construct a new Furniture Explosion Particle Sprite object
  //! @param count Number of particles in this sprite
  //! @param colour Base shard colour; each particle is darkened by a random amount from it.
  FurnitureExplosionParticleSprite( size_t count, sf::Color colour );

  //! @brief Advances the shard simulation by one frame (bounce, speed falloff).
  //! @param dt Time elapsed since the last frame.
  void simulate( sf::Time dt ) override;
  //! @brief Draws each particle as a jittered irregular polygon rather than the base class's dot.
  //! @param target Render target to draw to.
  //! @param states Render states (transform/blend mode) to draw with.
  void draw( sf::RenderTarget &target, sf::RenderStates states ) const override;

  //! @brief Every furniture shard sprite's tag must end with this: the player and NPC collision checks match on it.
  static constexpr std::string_view kTagSuffix = "particle.furnitureexplosion";

  //! @brief Tag of the shards spawned by Sys::UniversityApparatusSystem when lightning destroys a desk.
  static constexpr std::string_view kUniversityDeskTag = "university.desk.particle.furnitureexplosion";

private:
  //! @brief Base shard colour, see the constructor.
  sf::Color m_colour;
};

} // namespace Game::Cmp::Particle

#endif // SRC_COMPONENTS_PARTICLE_FurnitureExplosionParticleSprite_HPP__
