#ifndef SRC_COMPONENTS_UNIVERSITY_APPARATUSCONFIG_HPP__
#define SRC_COMPONENTS_UNIVERSITY_APPARATUSCONFIG_HPP__

#include <Components/LightningColours.hpp>
#include <Components/Player/Mortality.hpp>
#include <Systems/Stores/StoreKey.hpp>

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Time.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace Game::Cmp::University
{

//! @brief One res/json/apparatus.json entry: what an apparatus (Cmp::University::Apparatus) looks like, how long it
//!        takes and what it does. Loaded by Sys::ApparatusStore.
struct ApparatusConfig
{
  //! @brief The lab type an apparatus is placed in.
  enum class Room : std::uint8_t {
    //! @brief Cmp::University::ElectricalLab
    ELECTRICAL,
    //! @brief Cmp::University::MechanicalLab
    MECHANICAL
  };

  //! @brief How far the sprite jitters from its place through a phase, in world pixels: from start_px at the start of
  //!        the phase, growing steadily to end_px at its end. Both 0 is no shake.
  struct Shake
  {
    //! @brief Shake distance at the start of the phase.
    float start_px{ 0.f };
    //! @brief Shake distance at the end of the phase.
    float end_px{ 0.f };
  };

  //! @brief How its room is tinted through the warmup (Sprites::ApparatusPulseShader): pulsing on a sine wave, growing
  //!        stronger, then fading out once it runs.
  struct Tint
  {
    //! @brief The colour.
    sf::Color colour{ 200, 20, 20 };
    //! @brief Strength at the peak of a pulse, reached by the end of the warmup, in [0, 1].
    float strength{ 0.25f };
    //! @brief Pulses per second.
    float pulse_hz{ 0.6f };
    //! @brief The share of the strength left at the bottom of each pulse, in [0, 1]: 0 fades out completely.
    float trough{ 0.f };
    //! @brief How fast the strength eases in and out (Utils::Maths::exp_decay's rate): e-foldings per second.
    float fade_rate{ 4.f };
    //! @brief Once fading out, the strength below which the tint stops, in [0, 1).
    float off_strength{ 0.002f };
    //! @brief How far in from the room's walls the tint fades in, in grid cells: 0 is a hard edge.
    float edge_cells{ 1.f };
    //! @brief How much of the colour is added on top (brightening, so it shows in the dark) as well as mixed in.
    float add_weight{ 0.5f };
  };

  //! @brief From the lever pull until it runs.
  struct Warmup
  {
    //! @brief How long it lasts.
    sf::Time duration{ sf::seconds( 5.f ) };
    //! @brief audio.json sound looped through it.
    std::string sfx;
    //! @brief See Shake.
    Shake shake;
    //! @brief See Tint.
    Tint tint;
  };

  //! @brief What it does to its room while running, see Sys::UniversityApparatusSystem.
  enum class Effect : std::uint8_t {
    //! @brief Every damage tick a lightning bolt arcs from it to the player and each NPC in the room, damaging them.
    LIGHTNING,
    //! @brief Steam vapour (Cmp::University::SteamVapourCell, see Sys::FumeSystem) spreads out from it through
    //!        its room and on through open doors (closed doors and walls stop it) while it runs; every damage tick damages the player and NPCs standing in it.
    STEAM
  };

  //! @brief From the end of the warmup until it deactivates.
  struct Activation
  {
    //! @brief How long it lasts.
    sf::Time duration{ sf::seconds( 10.f ) };
    //! @brief audio.json sound looped through it.
    std::string sfx;
    //! @brief See Shake.
    Shake shake;
    //! @brief See Effect.
    Effect effect{ Effect::LIGHTNING };
    //! @brief Effect::LIGHTNING only: how its bolts are coloured, from its effect's optional "colours".
    Cmp::LightningColours lightning_colours{};
    //! @brief Effect::STEAM only: time between the steam's spreading steps. Each step every edge cell of the cloud spreads
    //!        to each free neighbour with a 1 in 2 chance.
    sf::Time steam_spread_interval{ sf::seconds( 0.25f ) };
    //! @brief Player health taken per damage tick.
    int player_damage{ 0 };
    //! @brief NPC health (out of 100) taken per damage tick.
    int npc_damage{ 0 };
    //! @brief Time between damage ticks. The first is at the start.
    sf::Time damage_interval{ sf::seconds( 1.f ) };
    //! @brief How the player dies if a damage tick kills them.
    Cmp::Player::Mortality::State player_death{ Cmp::Player::Mortality::State::SHOCKED };
    //! @brief Death animation played where an NPC killed by a damage tick stood.
    Sys::SpriteKey npc_death_anim{ "sprite.death.anim.bloodsplat" };
    //! @brief audio.json sound played when a damage tick kills an NPC.
    std::string npc_death_sfx{ "player_blood_splat" };
  };

  //! @brief From the end of the activation until it goes idle and its lever resets: its activation sfx fades out,
  //!        dropping in pitch.
  struct Deactivation
  {
    //! @brief How long it lasts: the activation sfx fades from full volume to silent over it.
    sf::Time duration{ sf::seconds( 3.f ) };
    //! @brief The pitch the activation sfx drops to by its end, falling steadily from 1 (as recorded).
    float sfx_end_pitch{ 0.5f };
  };

  //! @brief See Room.
  Room room{ Room::ELECTRICAL };
  //! @brief The main, multi-cell, blocking sprite.
  Sys::SpriteKey sprite;
  //! @brief Drawn over the main sprite while running, if set.
  std::optional<Sys::SpriteKey> overlay;
  //! @brief Time from the selected lever's pull until the objective doors open.
  sf::Time unlock_delay{ sf::seconds( 5.f ) };
  //! @brief See Warmup.
  Warmup warmup;
  //! @brief See Activation.
  Activation activation;
  //! @brief See Deactivation.
  Deactivation deactivation;
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_APPARATUSCONFIG_HPP__
