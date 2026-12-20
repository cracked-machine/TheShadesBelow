#include <Systems/Crypt/Variants/FloodedCryptVariant.hpp>

#include <Components/Crypt/FloodMap.hpp>
#include <Components/Crypt/RoomStart.hpp>
#include <Components/Persistent/WhirlpoolMaxCount.hpp>
#include <Components/Random.hpp>
#include <Systems/CryptSystem.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>

#include <spdlog/spdlog.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>

namespace Game::Sys::Crypt
{

namespace
{

//! @brief Hash a lattice point to [0, 1)
float lattice_value( std::uint32_t seed, int x, int y )
{
  std::uint32_t h = seed;
  h ^= static_cast<std::uint32_t>( x ) * 0x27d4eb2dU;
  h ^= static_cast<std::uint32_t>( y ) * 0x165667b1U;
  h ^= h >> 15U;
  h *= 0x85ebca6bU;
  h ^= h >> 13U;
  h *= 0xc2b2ae35U;
  h ^= h >> 16U;
  return static_cast<float>( h & 0xFFFFFFU ) / static_cast<float>( 0x1000000U );
}

//! @brief Smoothed bilinear value noise in [0, 1) over a lattice `spacing` cells apart
float value_noise( std::uint32_t seed, int cell_x, int cell_y, int spacing )
{
  const float fx = static_cast<float>( cell_x ) / static_cast<float>( spacing );
  const float fy = static_cast<float>( cell_y ) / static_cast<float>( spacing );
  const int x0 = static_cast<int>( std::floor( fx ) );
  const int y0 = static_cast<int>( std::floor( fy ) );
  const auto smooth = []( float t ) { return t * t * ( 3.f - ( 2.f * t ) ); };
  const float tx = smooth( fx - static_cast<float>( x0 ) );
  const float ty = smooth( fy - static_cast<float>( y0 ) );

  const float top = std::lerp( lattice_value( seed, x0, y0 ), lattice_value( seed, x0 + 1, y0 ), tx );
  const float bottom = std::lerp( lattice_value( seed, x0, y0 + 1 ), lattice_value( seed, x0 + 1, y0 + 1 ), tx );
  return std::lerp( top, bottom, ty );
}

} // namespace

void FloodedCryptVariant::generate( sf::Vector2u map_size_grid )
{
  FixedCryptVariant::generate( map_size_grid );

  auto &reg = m_crypt.reg();
  const auto seed = static_cast<std::uint32_t>( Cmp::RandomInt( 0, std::numeric_limits<int>::max() ).gen() );
  const std::uint32_t fine_seed = seed ^ 0x9e3779b9U;

  // the player arrives in the start room: keep it shallow so they never spawn slowed
  const sf::FloatRect start_room = m_crypt.get_crypt_room_start().second;

  Cmp::Crypt::FloodMap flood;
  flood.size_cells = map_size_grid;
  flood.depth.assign( static_cast<std::size_t>( map_size_grid.x ) * map_size_grid.y, Cmp::Crypt::FloodDepth::LOW );

  std::size_t high_cells = 0;
  for ( unsigned y = 0; y < map_size_grid.y; ++y )
  {
    for ( unsigned x = 0; x < map_size_grid.x; ++x )
    {
      const int cx = static_cast<int>( x );
      const int cy = static_cast<int>( y );
      const sf::Vector2f cell_centre{ ( static_cast<float>( x ) + 0.5f ) * Constants::kGridSizePxF.x,
                                      ( static_cast<float>( y ) + 0.5f ) * Constants::kGridSizePxF.y };
      if ( start_room.contains( cell_centre ) ) continue;

      const float noise = ( 0.7f * value_noise( seed, cx, cy, kCoarseSpacing ) ) + ( 0.3f * value_noise( fine_seed, cx, cy, kFineSpacing ) );
      if ( noise > kHighWaterThreshold )
      {
        flood.depth[( static_cast<std::size_t>( y ) * map_size_grid.x ) + x] = Cmp::Crypt::FloodDepth::HIGH;
        ++high_cells;
      }
    }
  }

  SPDLOG_INFO( "Flooded crypt: {} of {} cells are deep water", high_cells, flood.depth.size() );
  reg.emplace_or_replace<Cmp::Crypt::FloodMap>( reg.create(), std::move( flood ) );
}

void FloodedCryptVariant::update( sf::Time dt )
{
  FixedCryptVariant::update( dt );
  // what crawls out of a crumbled rotten wall
  static const std::array<Sys::NpcKey, 3> kRottenWallSpawns{ "npc.slug", "npc.maggot", "npc.rat" };
  m_crypt.crumble_nearby_rotten_walls( kRottenWallSpawns );
}

void FloodedCryptVariant::on_passages_connected()
{
  // the only NPCs in this crypt crawl out of these walls
  m_crypt.add_rotten_walls( kRottenWallsPerRoom );
  // after the chests and spike traps, which the whirlpools must keep clear of
  m_crypt.add_whirlpools( Sys::PersistSystem::get<Cmp::Persist::WhirlpoolMaxCount>( m_crypt.reg() ).get_value() );
}

} // namespace Game::Sys::Crypt
