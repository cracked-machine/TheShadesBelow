#include <Systems/Threats/SinkHoleHazardSystem.hpp>

#include <Components/Hazard/SinkholeCorners.hpp>
#include <Components/Player/HazardBalance.hpp>
#include <Events/PlayerMortalityEvent.hpp>
#include <Systems/Threats/HazardFieldSystemShared.hpp>
#include <Utils/Collision.hpp>

#include <array>
#include <cstdint>
#include <string_view>
#include <utility>

namespace Game::Sys
{

template class HazardFieldSystem<SinkHoleHazardSystem, Cmp::SinkholeCell>;

namespace
{

//! @brief Bit flags for a sinkhole cell's open sides - a set bit means the neighbour on that side is also a sinkhole.
enum SinkholeSide : unsigned { kNorth = 1u, kSouth = 2u, kEast = 4u, kWest = 8u };

//! @brief Sinkhole edge sprite keys indexed by SinkholeSide bitmask (N=1, S=2, E=4, W=8).
constexpr std::array<std::string_view, 16> kSinkholeSprites{
    "sprite.graveyard.hazard.sinkhole_all_sides",           // 0
    "sprite.graveyard.hazard.sinkhole_no_north",            // N
    "sprite.graveyard.hazard.sinkhole_no_south",            // S
    "sprite.graveyard.hazard.sinkhole_no_north_south",      // N|S
    "sprite.graveyard.hazard.sinkhole_no_east",             // E
    "sprite.graveyard.hazard.sinkhole_no_east_north",       // N|E
    "sprite.graveyard.hazard.sinkhole_no_south_east",       // S|E
    "sprite.graveyard.hazard.sinkhole_no_north_south_east", // N|S|E
    "sprite.graveyard.hazard.sinkhole_no_west",             // W
    "sprite.graveyard.hazard.sinkhole_no_west_north",       // N|W
    "sprite.graveyard.hazard.sinkhole_no_south_west",       // S|W
    "sprite.graveyard.hazard.sinkhole_no_north_south_west", // N|S|W
    "sprite.graveyard.hazard.sinkhole_no_east_west",        // E|W
    "sprite.graveyard.hazard.sinkhole_no_north_east_west",  // N|E|W
    "sprite.graveyard.hazard.sinkhole_no_south_east_west",  // S|E|W
    "sprite.graveyard.hazard.sinkhole_no_sides",            // N|S|E|W
};

//! @brief Cardinal grid offsets paired with the SinkholeSide bit they set.
const std::array<std::pair<sf::Vector2f, unsigned>, 4> kSinkholeNeighbourOffsets{ {
    { { 0.f, -Constants::kGridSizePxF.y }, kNorth },
    { { 0.f, Constants::kGridSizePxF.y }, kSouth },
    { { Constants::kGridSizePxF.x, 0.f }, kEast },
    { { -Constants::kGridSizePxF.x, 0.f }, kWest },
} };

//! @brief Diagonal grid offsets, each paired with the two SinkholeSide bits that must be open for an inner
//! corner and the Cmp::Hazard::SinkholeCorners bit set when the diagonal itself is not a sinkhole.
struct SinkholeDiagonal
{
  sf::Vector2f offset;
  unsigned sides;
  uint8_t corner;
};
const std::array<SinkholeDiagonal, 4> kSinkholeDiagonalOffsets{ {
    { { Constants::kGridSizePxF.x, -Constants::kGridSizePxF.y }, kNorth | kEast, Cmp::Hazard::SinkholeCorners::kNorthEast },
    { { -Constants::kGridSizePxF.x, -Constants::kGridSizePxF.y }, kNorth | kWest, Cmp::Hazard::SinkholeCorners::kNorthWest },
    { { Constants::kGridSizePxF.x, Constants::kGridSizePxF.y }, kSouth | kEast, Cmp::Hazard::SinkholeCorners::kSouthEast },
    { { -Constants::kGridSizePxF.x, Constants::kGridSizePxF.y }, kSouth | kWest, Cmp::Hazard::SinkholeCorners::kSouthWest },
} };

} // namespace

void SinkHoleHazardSystem::on_cell_promoted( entt::entity entity, const Cmp::Position &pos ) { retile_sinkhole_cell_and_neighbours( entity, pos ); }

bool SinkHoleHazardSystem::on_player_contact( entt::entity pc_entt, [[maybe_unused]] Cmp::PlayerStats &player_stats,
                                              const Cmp::Position &player_pos, entt::entity hazard_entt, const Cmp::Position &hazard_pos )
{
  // balancing over a lethal hazard's edge: PlayerSystem::update_hazard_balance() decides whether they fall into that
  // cell, but a new cell opening under them still kills them below
  const auto *balance_cmp = reg().try_get<Cmp::Player::HazardBalance>( pc_entt );
  if ( balance_cmp and balance_cmp->hazard == hazard_entt ) return false;
  // centre probe, matching PlayerSystem's balance window (Cmp::Player::HazardBalance) which holds the player half over the edge
  if ( not Utils::Collision::lethal_hazard_probe( reg(), player_pos ).findIntersection( hazard_pos ) ) return false;

  // trigger death animation
  get_systems_event_queue().trigger( Events::PlayerMortalityEvent( Cmp::Player::Mortality::State::FALLING, Utils::Player::get_position( reg() ) ) );
  return true;
}

void SinkHoleHazardSystem::update_sinkhole_sprite( entt::entity entity, const Cmp::Position &pos )
{
  unsigned mask = 0;
  for ( const auto &[offset, side] : kSinkholeNeighbourOffsets )
  {
    if ( has_hazard_at( pos, offset ) ) mask |= side;
  }

  uint8_t corner_mask = 0;
  for ( const auto &diagonal : kSinkholeDiagonalOffsets )
  {
    if ( ( mask & diagonal.sides ) == diagonal.sides and not has_hazard_at( pos, diagonal.offset ) ) corner_mask |= diagonal.corner;
  }
  if ( corner_mask != 0 ) { reg().emplace_or_replace<Cmp::Hazard::SinkholeCorners>( entity, corner_mask ); }
  else { reg().remove<Cmp::Hazard::SinkholeCorners>( entity ); }

  if ( auto *anim_cmp = reg().try_get<Cmp::AnimData>( entity ) ) { anim_cmp->m_sprite_type = Sys::SpriteKey( std::string( kSinkholeSprites[mask] ) ); }
}

void SinkHoleHazardSystem::retile_sinkhole_cell_and_neighbours( entt::entity entity, const Cmp::Position &pos )
{
  update_sinkhole_sprite( entity, pos );

  auto retile_at = [&]( sf::Vector2f offset )
  {
    for ( auto neighbour : m_field_sm.at( Cmp::Position( pos.position + offset, Constants::kGridSizePxF ) ) )
    {
      if ( neighbour == entity or not reg().valid( neighbour ) ) continue;
      const auto *neighbour_pos = reg().try_get<Cmp::Position>( neighbour );
      if ( not neighbour_pos or not reg().all_of<Cmp::SinkholeCell>( neighbour ) ) continue;
      update_sinkhole_sprite( neighbour, *neighbour_pos );
    }
  };
  // side neighbours gain an open edge; diagonal neighbours may lose an inner corner
  for ( const auto &[offset, side] : kSinkholeNeighbourOffsets )
    retile_at( offset );
  for ( const auto &diagonal : kSinkholeDiagonalOffsets )
    retile_at( diagonal.offset );
}

} // namespace Game::Sys
