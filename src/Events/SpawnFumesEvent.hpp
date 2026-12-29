#ifndef SRC_EVENTS_SPAWNFUMESEVENT_HPP__
#define SRC_EVENTS_SPAWNFUMESEVENT_HPP__

#include <Components/Hazard/FumeCloud.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Time.hpp>

#include <optional>

namespace Game::Events
{

//! @brief Release a cloud of fumes over an area, e.g. an opened grave's footprint.
//! @tparam FumeType The marker the cloud and its cells get: Cmp::GraveDampCell or Cmp::University::SteamVapourCell.
//! @note Consumed by Sys::FumeSystem, which creates a Cmp::FumeCloud and seeds one Cmp::FumeCell per grid cell of the
//! area, then lets it spread.
template <typename FumeType>
struct SpawnFumesEvent
{
  //! @brief World-space pixel rect the cloud starts over: every grid cell it overlaps.
  sf::FloatRect area;
  //! @brief See Cmp::FumeCloud::radius_px.
  std::optional<float> radius_px;
  //! @brief See Cmp::FumeCloud::bounds.
  std::optional<sf::IntRect> bounds;
  //! @brief See Cmp::FumeCloud::spread_period.
  sf::Time spread_period{ sf::seconds( 1.f ) };
  //! @brief How long the seed cells live; spread cells live no longer than the cell they spread from.
  sf::Time lifetime{ sf::seconds( 1.f ) };
  //! @brief See Cmp::FumeCloud::damage.
  Cmp::FumeCloud::Damage damage;
};

} // namespace Game::Events

#endif // SRC_EVENTS_SPAWNFUMESEVENT_HPP__
