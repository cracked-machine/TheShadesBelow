#include <Components/FractalCurve.hpp>
#include <Factory/LightningFactory.hpp>
#include <Utils/Fractal.hpp>

#include <SFML/System/Time.hpp>
#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <ranges>
#include <vector>

namespace Game::Factory::Lightning
{

void create_strike( entt::registry &reg, sf::Vector2f origin, sf::Vector2f target, const Cmp::LightningColours &colours, int strike_count )
{
  // 1 = 2 segments, 2 = 4 segments, 3 = 8 segments, 4 = 16 segments
  constexpr int kSegmentDivisions = 5;
  constexpr Cmp::LightningStrike::AngleDeviations kDeviations{ .inner = 8.f, .outer = 8.f };
  constexpr int kMaxLinesPerStrike = 5;

  for ( [[maybe_unused]] auto strike : std::views::iota( 0, strike_count ) )
  {
    Cmp::LightningStrike ls_cmp( origin, target, kDeviations, kStrikeDuration, colours );
    for ( [[maybe_unused]] auto division : std::views::iota( 0, kSegmentDivisions ) )
    {
      Utils::Fractal::subdivide( ls_cmp.sequence, ls_cmp.m_deviations, kMaxLinesPerStrike );
    }
    SPDLOG_DEBUG( "Lightning strike main segment count: {}", ls_cmp.sequence.size() - 1 );

    const auto strike_entt = reg.create();
    reg.emplace<Cmp::LightningStrike>( strike_entt, std::move( ls_cmp ) );
    SPDLOG_DEBUG( "Created lightning strike {}", static_cast<uint32_t>( strike_entt ) );
  }
}

void destroy_expired_strikes( entt::registry &reg )
{
  std::vector<entt::entity> expired;
  for ( auto [strike_entt, strike_cmp] : reg.view<Cmp::LightningStrike>().each() )
  {
    if ( strike_cmp.timer >= strike_cmp.duration ) expired.push_back( strike_entt );
  }
  for ( const auto strike_entt : expired )
  {
    reg.destroy( strike_entt );
    SPDLOG_DEBUG( "Destroyed lightning strike {}", static_cast<uint32_t>( strike_entt ) );
  }
}

} // namespace Game::Factory::Lightning
