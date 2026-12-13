#ifndef SRC_COMPONENTS_RUIN_COBWEB_HPP__
#define SRC_COMPONENTS_RUIN_COBWEB_HPP__

#include <string_view>

namespace Game::Cmp::Ruin
{

//! @brief The cobweb world item (see res/json/items.json). Cobwebs are grass-like plants: spun by NPCs with
//! Cmp::Npc::WebSpinner via Events::CreatePlantEvent, and destroyed by a shovel or torch fire like any other plant.
inline constexpr std::string_view kCobwebItem = "item.plant.cobweb";

//! @brief Marks a cobweb plant (Cmp::PlantMultiBlock). The player is slowed while colliding with an intact cobweb.
class Cobweb
{
public:
  //! @brief Remaining integrity of the cobweb; the player is only slowed while this is greater than zero.
  int integrity{ 100 };
};

} // namespace Game::Cmp::Ruin

#endif // SRC_COMPONENTS_RUIN_COBWEB_HPP__
