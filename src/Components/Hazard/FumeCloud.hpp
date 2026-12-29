#ifndef SRC_COMPONENTS_HAZARD_FUMECLOUD_HPP__
#define SRC_COMPONENTS_HAZARD_FUMECLOUD_HPP__

#include <Components/Player/Mortality.hpp>
#include <Systems/Stores/StoreKey.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

#include <optional>
#include <string>

namespace Game::Cmp
{

//! @brief One release of fumes, on its own entity: its Cmp::FumeCell entities (FieldCell::field) spread, age and
//! despawn as it says, and it is destroyed with its last cell. See Sys::FumeSystem.
struct FumeCloud
{
  //! @brief What a cloud does to those standing in its cells, once every `interval`.
  struct Damage
  {
    //! @brief Health the player loses. See Sys::PlayerSystem.
    int player{ 0 };
    //! @brief Health each NPC loses. See Sys::NpcSystem.
    int npc{ 0 };
    //! @brief Health each plant (grass included) loses. See Sys::PlantSystem.
    int plant{ 0 };
    //! @brief Time between damage ticks.
    sf::Time interval{ sf::seconds( 1.f ) };
    //! @brief How the player dies if it kills them.
    Player::Mortality::State player_death{ Player::Mortality::State::SUFFOCATED };
    //! @brief Death animation played where an NPC it kills stood, or std::nullopt for none.
    std::optional<Sys::SpriteKey> npc_death_anim{ std::nullopt };
    //! @brief audio.json sound played when it kills an NPC, or std::nullopt for none.
    std::optional<std::string> npc_death_sfx{ std::nullopt };
  };

  //! @brief Where it was released, in world pixels.
  sf::Vector2f origin;
  //! @brief If set, it spreads no further than this from `origin`, in world pixels.
  std::optional<float> radius_px;
  //! @brief If set, the grid cells it never leaves, e.g. a room's interior.
  std::optional<sf::IntRect> bounds;
  //! @brief Time between its spreading steps.
  sf::Time spread_period{ sf::seconds( 1.f ) };
  //! @brief Time since its last spreading step.
  sf::Time since_spread{ sf::Time::Zero };
  //! @brief See Damage.
  Damage damage;
  //! @brief Time since it last damaged the player. Sys::FumeSystem advances it, Sys::PlayerSystem resets it.
  sf::Time player_tick{ sf::Time::Zero };
  //! @brief Time since it last damaged the NPCs. Sys::FumeSystem advances it, Sys::NpcSystem resets it.
  sf::Time npc_tick{ sf::Time::Zero };
  //! @brief Time since it last damaged the plants. Sys::FumeSystem advances it, Sys::PlantSystem resets it.
  sf::Time plant_tick{ sf::Time::Zero };
};

} // namespace Game::Cmp

#endif // SRC_COMPONENTS_HAZARD_FUMECLOUD_HPP__
