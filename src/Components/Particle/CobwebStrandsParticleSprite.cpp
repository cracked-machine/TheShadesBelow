#include <Components/Particle/CobwebStrandsParticleSprite.hpp>

#include <Components/Random.hpp>

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Vertex.hpp>

#include <cmath>
#include <numbers>
#include <random>
#include <vector>

namespace Game::Cmp::Particle
{

//! @brief Implementation detail — do not use externally
namespace detail
{
void CobwebStrandParticle::emit()
{
  m_color_variation = Cmp::RandomInt( 0, 40 ).gen();

  // do_emit() already assigned this particle's own randomly-chosen lifetime before calling emit();
  // capture it so speed falloff eases out relative to THIS particle's lifespan, not the sprite-wide max
  m_initial_lifetime = m_lifetime;

  static std::random_device rd;
  static std::mt19937 rng( rd() );

  // desync each particle's bounce so they don't all wobble in lockstep
  static std::uniform_real_distribution<float> bounce_phase_dist( 0.f, 2.f * std::numbers::pi_v<float> );
  // random orientation for the drawn line, independent of the direction it travels in
  static std::uniform_real_distribution<float> rotation_dist( 0.f, 360.f );

  const sf::Angle angle = sf::degrees( m_angle_range( rng ) );
  const float speed = m_speed_range( rng );
  m_vertex.position = m_emitter_position;
  m_velocity = sf::Vector2f( speed, angle );
  m_bounce_phase = bounce_phase_dist( rng );
  m_rotation = sf::degrees( rotation_dist( rng ) );
}
} // namespace detail

CobwebStrandsParticleSprite::CobwebStrandsParticleSprite( size_t count )
    : SpriteBase( count )
{
}

void CobwebStrandsParticleSprite::simulate( sf::Time dt )
{
  for ( auto &p : m_particles_list )
  {
    p.m_lifetime -= dt;

    // if the particle is dead, respawn it
    if ( p.m_lifetime <= sf::Time::Zero and not try_emit( p ) ) continue;

    // speed drops off sharply early on and eases out near zero, relative to this particle's own lifetime
    const float initial_lifetime = p.m_initial_lifetime.asSeconds();
    const float lifetime_ratio = initial_lifetime > 0.f ? p.m_lifetime.asSeconds() / initial_lifetime : 0.f;
    const float speed_falloff = lifetime_ratio * lifetime_ratio * lifetime_ratio * lifetime_ratio;
    p.m_vertex.position += p.m_velocity * speed_falloff * dt.asSeconds();

    // bounce: a sine wave on the Y-axis whose frequency ramps up as the strand settles, while its amplitude
    // fades out with the lifetime. Frequency is integrated into a running phase to avoid discontinuities.
    constexpr float kBounceFreqStart = 1.5f;
    constexpr float kBounceFreqEnd = 5.f;
    constexpr float kBounceAmplitude = 20.f;
    const float bounce_amplitude_falloff = std::pow( lifetime_ratio, 2.5f );
    const float bounce_freq = kBounceFreqStart + ( ( kBounceFreqEnd - kBounceFreqStart ) * ( 1.f - lifetime_ratio ) );
    p.m_bounce_phase += 2.f * std::numbers::pi_v<float> * bounce_freq * dt.asSeconds();
    p.m_vertex.position.y += kBounceAmplitude * bounce_amplitude_falloff * std::sin( p.m_bounce_phase ) * dt.asSeconds();

    // pale silvery grey, like the cobweb sprite
    const auto shade = static_cast<std::uint8_t>( 200 + p.m_color_variation );
    p.m_vertex.color = sf::Color( shade, shade, shade, 255 );
  }
}

void CobwebStrandsParticleSprite::draw( sf::RenderTarget &target, sf::RenderStates states ) const
{
  states.texture = nullptr;
  states.blendMode = sf::BlendAlpha;

  // two vertices per strand: SFML draws sf::PrimitiveType::Lines as 1 pixel hairlines
  std::vector<sf::Vertex> verts;
  verts.reserve( m_particles_list.size() * 2 );

  for ( const auto &p : m_particles_list )
  {
    const sf::Vector2f half_strand = sf::Vector2f( p.m_size, 0.f ).rotatedBy( p.m_rotation );
    const auto pos = m_world_to_screen( p.m_vertex.position );
    verts.push_back( { pos - half_strand, p.m_vertex.color } );
    verts.push_back( { pos + half_strand, p.m_vertex.color } );
  }

  target.draw( verts.data(), verts.size(), sf::PrimitiveType::Lines, states );
}

} // namespace Game::Cmp::Particle
