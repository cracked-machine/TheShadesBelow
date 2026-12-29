#include <Utils/Fractal.hpp>

#include <Components/Random.hpp>
#include <Utils/Maths.hpp>

#include <spdlog/spdlog.h>

#include <iterator>
#include <ranges>
#include <utility>

namespace Game::Utils::Fractal
{

void subdivide( std::vector<std::vector<sf::Vertex>> &sequence, Cmp::FractalCurve::AngleDeviations deviations, int lines_per_row )
{
  if ( sequence.size() < 2 )
  {
    SPDLOG_WARN( "Fractal curve has fewer than two rows. Skipping segment division step." );
    return;
  }

  std::vector<std::vector<sf::Vertex>> result;
  result.reserve( ( sequence.size() * 2 ) - 1 );
  auto inner_deviation_rng = Cmp::RandomFloat( 0, deviations.inner );
  auto outer_deviation_rng = Cmp::RandomFloat( 0, deviations.outer );
  auto row_size_rng = Cmp::RandomInt( 1, lines_per_row );

  auto perp_direction_rng = Cmp::RandomInt( 0, 1 );
  int offset_pick = perp_direction_rng.gen();

  for ( auto curr_row_iter = sequence.begin(); curr_row_iter < sequence.end(); curr_row_iter++ )
  {
    result.push_back( { *curr_row_iter } );
    auto next_row_iter = std::next( curr_row_iter );
    if ( next_row_iter == sequence.end() ) { break; }
    if ( next_row_iter->empty() ) { break; }

    std::vector<sf::Vertex> next_row;
    for ( auto idx : std::views::iota( 0, 3 ) )
    {
      // insert new vertex between existing pair
      // use curr_row[0] as the default point for all mid vertices
      sf::Vector2f midpoint = ( curr_row_iter->at( 0 ).position + next_row_iter->at( 0 ).position ) / 2.f;

      // add random perpendicular offset
      sf::Vector2f direction = next_row_iter->at( 0 ).position - curr_row_iter->at( 0 ).position;
      // use length threshold instead of exact zero comparison
      if ( direction.length() < 0.01f ) { continue; }

      sf::Vector2f offsetVector;
      if ( offset_pick == 0 ) { offsetVector = { -direction.y, direction.x }; } // rotate 90 degrees
      else { offsetVector = { direction.y, direction.x }; }                     // rotate -90 degrees
      auto normalized = Utils::Maths::normalized( offsetVector );
      if ( not normalized.has_value() ) { continue; } // normalise the offset to within +/-1

      if ( idx == 0 ) { midpoint += normalized.value() * inner_deviation_rng.gen(); }
      else { midpoint += normalized.value() * outer_deviation_rng.gen(); }

      if ( idx == 0 ) { next_row.push_back( sf::Vertex( midpoint ) ); }
      else { next_row.push_back( sf::Vertex( midpoint ) ); }
    }
    if ( not next_row.empty() ) { result.emplace_back( next_row ); } // only add if we produced vertices
  }

  sequence = std::move( result );
}

} // namespace Game::Utils::Fractal
