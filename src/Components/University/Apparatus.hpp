#ifndef SRC_COMPONENTS_UNIVERSITY_APPARATUS_HPP__
#define SRC_COMPONENTS_UNIVERSITY_APPARATUS_HPP__

#include <Systems/Stores/StoreKey.hpp>

#include <SFML/System/Time.hpp>
#include <entt/entity/entity.hpp>

#include <cstdint>

namespace Game::Cmp::University
{

//! @brief An apparatus in the centre of an electrical or mechanical lab: the machine keeping the authored room's doors
//!        locked, and a trap. On the Cmp::University::ApparatusMultiBlock root entity.
//! @details Pulling the room's lever (Cmp::University::Lever) starts the warmup: it shakes, plays its warmup sfx, and
//!          its room pulses red (Sprites::ApparatusPulseShader). After the warmup duration it runs: it plays its
//!          activation sfx and damages the player and NPCs in its room with lightning or steam vapour. After the
//!          activation duration it stops, fading its activation sfx out, then goes idle again and its lever resets. Configured by
//!          res/json/apparatus.json (Cmp::University::ApparatusConfig), placed by
//!          Sys::ProcGen::UniversityBuildingGenerator (see Factory::University::create_apparatus()) and run by
//!          Sys::UniversityApparatusSystem.
struct Apparatus
{
  //! @brief What the apparatus is doing.
  enum class State : std::uint8_t {
    //! @brief Waiting for its lever.
    IDLE,
    //! @brief Its lever is pulled: shaking, its room tinted, until the warmup duration is up.
    WARMUP,
    //! @brief Running: lightning or steam vapour damaging its room until the activation duration is up.
    ACTIVE,
    //! @brief Its run is over: no more damage, shake or overlay, while its activation sfx fades out and drops in pitch.
    //!        Then IDLE.
    DEACTIVATING
  };

  //! @brief Its res/json/apparatus.json key.
  Sys::ApparatusKey type;
  //! @brief The Cmp::University::Room entity it stands in: everyone inside it is damaged while it runs.
  entt::entity room{ entt::null };
  //! @brief The Cmp::University::Lever entity that starts it, or entt::null if its room has none.
  entt::entity lever{ entt::null };
  //! @brief The overlay sprite entity while running, else entt::null.
  entt::entity overlay{ entt::null };
  //! @brief See State.
  State state{ State::IDLE };
  //! @brief Time spent in the current state.
  sf::Time elapsed{ sf::Time::Zero };
  //! @brief Time since the last damage tick, while running: when the lightning bolts are drawn.
  sf::Time since_damage{ sf::Time::Zero };
  //! @brief Effect::LIGHTNING only: time since it last damaged the player. Sys::UniversityApparatusSystem advances it
  //!        while running, Sys::PlayerSystem resets it.
  sf::Time player_tick{ sf::Time::Zero };
  //! @brief Effect::LIGHTNING only: time since it last damaged the NPCs. Sys::UniversityApparatusSystem advances it
  //!        while running, Sys::NpcSystem resets it.
  sf::Time npc_tick{ sf::Time::Zero };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_APPARATUS_HPP__
