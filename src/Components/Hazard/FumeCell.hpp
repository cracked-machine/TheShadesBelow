#ifndef SRC_COMPONENTS_HAZARD_FUMECELL_HPP__
#define SRC_COMPONENTS_HAZARD_FUMECELL_HPP__

#include <Components/Hazard/FieldCell.hpp>

#include <SFML/System/Time.hpp>

namespace Game::Cmp
{

//! @brief A single cell of a fume cloud (Cmp::FumeCloud). Unlike the terrain hazards (Cmp::SinkholeCell,
//! Cmp::CorruptionCell) it sits on its own entity over the world tile and leaves the tile, obstacles and items alone.
//! FieldCell::field is its Cmp::FumeCloud entity, FieldCell::active is cleared once it can no longer spread, and it
//! despawns once `age` reaches `lifetime`. A marker says which kind of fumes it is: Cmp::GraveDampCell or
//! Cmp::University::SteamVapourCell. See Sys::FumeSystem.
struct FumeCell : public Hazard::FieldCell
{
  //! @brief Construct a new fume cell.
  //! @param cloud The Cmp::FumeCloud entity it belongs to.
  //! @param lifetime_time How long this cell lives in total.
  FumeCell( entt::entity cloud, sf::Time lifetime_time )
      : lifetime( lifetime_time )
  {
    field = cloud;
  }

  //! @brief Time since this cell appeared.
  sf::Time age{ sf::Time::Zero };
  //! @brief How long this cell lives in total; it is destroyed once age reaches it.
  sf::Time lifetime;
};

} // namespace Game::Cmp

#endif // SRC_COMPONENTS_HAZARD_FUMECELL_HPP__
