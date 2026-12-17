#ifndef SRC_COMPONENTS_HAZARD_GRAVEDAMPCELL_HPP__
#define SRC_COMPONENTS_HAZARD_GRAVEDAMPCELL_HPP__

#include <Components/Hazard/FieldCell.hpp>

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

namespace Game::Cmp
{

//! @brief A single cell of a GraveDamp cloud: noxious fumes released by an opened grave. Unlike the terrain hazards
//! (Cmp::SinkholeCell, Cmp::CorruptionCell) it sits on its own entity over the world tile and leaves the tile, obstacles
//! and items alone. It drains the health of anyone standing in it, withers plants, and despawns once `age` reaches
//! `lifetime`. FieldCell::active is cleared once the cell can no longer spread. See Sys::GraveDampSystem.
struct GraveDampCell : public Hazard::FieldCell
{
  //! @brief Construct a new GraveDamp cell.
  //! @param origin_px Centre of the grave that released the cloud; the cloud spreads no further than
  //! Cmp::Persist::GraveDampSpreadRadius from it.
  //! @param lifetime_time How long this cell lives in total.
  GraveDampCell( sf::Vector2f origin_px, sf::Time lifetime_time )
      : origin( origin_px ),
        lifetime( lifetime_time )
  {
  }

  //! @brief Centre of the grave that released the cloud, in world pixels.
  sf::Vector2f origin;
  //! @brief Time since this cell appeared.
  sf::Time age{ sf::Time::Zero };
  //! @brief How long this cell lives in total; it is destroyed once age reaches it.
  sf::Time lifetime;
};

} // namespace Game::Cmp

#endif // SRC_COMPONENTS_HAZARD_GRAVEDAMPCELL_HPP__
