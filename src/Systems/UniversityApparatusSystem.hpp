#ifndef SRC_SYSTEMS_UNIVERSITYAPPARATUSSYSTEM_HPP__
#define SRC_SYSTEMS_UNIVERSITYAPPARATUSSYSTEM_HPP__

#include <Components/Random.hpp>
#include <Components/University/ApparatusConfig.hpp>
#include <Systems/BaseSystem.hpp>

#include <Systems/Threats/GraveDampSystem.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <entt/entity/entity.hpp>

#include <functional>
#include <optional>
#include <set>
#include <string>

namespace Game::Cmp::University
{
struct Apparatus;
} // namespace Game::Cmp::University

namespace Game::Sys
{

//! @brief Runs the university's apparatus (Cmp::University::Apparatus), as configured by res/json/apparatus.json.
//! @details A pulled lever (see Sys::UniversityLeverSystem) puts its apparatus in WARMUP: it shakes
//!          (Cmp::AbsoluteRenderOffset, as its apparatus.json "warmup" "shake" says) with its warmup sfx looping, while
//!          Sprites::ApparatusPulseShader tints its room. After the warmup duration it is ACTIVE: it shakes as its
//!          "activation" "shake" says, shows its overlay sprite if it has one, loops its activation sfx, and every
//!          damage interval (the first at once) damages the player and NPCs, an NPC taken to zero health dying via
//!          Events::DestroyNpcEvent. Its "effect" decides who is hit:
//!          - "lightning": everyone in its room, each struck by a bolt from it (Factory::Lightning::create_strike()).
//!          - "damp": everyone in its grave damp (Cmp::University::ApparatusDamp), which spreads out from it to fill the
//!            room. The cloud thins out after the run, drawn by Sprites::GraveDampShader. It is not
//!            Sys::GraveDampSystem's: that system and its own damage rules don't run in the university.
//!          After the activation duration it is IDLE again and its lever resets, so it can be pulled again. Each sfx is
//!          one shared sound, played while any apparatus needs it.
class UniversityApparatusSystem : public BaseSystem
{
public:
  //! @brief Construct a new UniversityApparatusSystem object
  UniversityApparatusSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Advance every apparatus, see the class details.
  void update( sf::Time dt );

  //! @brief Stop every sfx the apparatus are playing, e.g. on leaving the scene.
  void stop_sounds();

private:
  //! @brief Shake the apparatus; start it once the warmup duration is up.
  void update_warmup( entt::entity apparatus_entt, Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config );

  //! @brief Shake the apparatus, spread its damp, and damage the room; stop once the activation duration is up.
  void update_active(
      entt::entity apparatus_entt, Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config, sf::Time dt
  );

  //! @brief Jitter the apparatus by a phase's shake.
  //! @param progress How far through the phase it is, in [0, 1].
  void shake(
      entt::entity apparatus_entt, const Cmp::University::ApparatusConfig &config, const Cmp::University::ApparatusConfig::Shake &shake,
      float progress
  );

  //! @brief WARMUP -> ACTIVE: release the damp over the apparatus, show the overlay, and deal the first damage.
  void activate( entt::entity apparatus_entt, Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config );

  //! @brief ACTIVE -> IDLE: stop shaking, hide the overlay, and reset the lever.
  void deactivate( entt::entity apparatus_entt, Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config );

  //! @brief How long a grave damp cell released now lives: until the run ends, give or take, then
  //!        Sprites::GraveDampShader::kFadeOut thinning out.
  sf::Time damp_lifetime( const Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config );

  //! @brief One spreading step of the apparatus's grave damp: each edge cell takes each neighbour in the room not yet
  //!        reached with a 1 in 2 chance. A cell with none left stops spreading (FieldCell::active = false).
  void spread_damp( entt::entity apparatus_entt, const Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config );

  //! @brief Age every apparatus's grave damp cells, and destroy those whose lifetime is up.
  void age_damp( sf::Time dt );

  //! @brief Damage tick: damage the player and the NPCs in the apparatus's room (Effect::LIGHTNING) or in its cloud
  //!        (Effect::DAMP). With lightning, a bolt arcs from the apparatus to each of them, or to a random spot in the
  //!        room if no one is there.
  void damage_room( entt::entity apparatus_entt, const Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config );

  //! @brief Damage the player, if `is_hit` says their position is hit. A cough with damp, else the damage sfx.
  //! @return The player's centre if they were hit.
  std::optional<sf::Vector2f>
  damage_player( const std::function<bool( const sf::FloatRect & )> &is_hit, const Cmp::University::ApparatusConfig &config );

  //! @brief Set the apparatus's drawing offset: its sprite sheet's "render_offset" plus `shake`.
  void set_render_offset( entt::entity apparatus_entt, const Cmp::University::ApparatusConfig &config, sf::Vector2f shake );

  //! @brief Loop the sfx in `wanted`, and stop those playing that no longer are.
  void play_sounds( const std::set<std::string> &wanted );

  //! @brief The looping sfx being played, see play_sounds().
  std::set<std::string> m_playing;
  //! @brief Shake direction per frame, in [-1, 1].
  Cmp::RandomFloat m_shake{ -1.f, 1.f };
  //! @brief 0 or 1: the damp takes a neighbour on a 0, see spread_damp().
  Cmp::RandomInt m_spread_picker{ 0, 1 };
  //! @brief Extra lifetime given to each grave damp cell, in seconds, so the cloud breaks up unevenly.
  Cmp::RandomFloat m_damp_jitter{ 0.f, 1.5f };
  //! @brief Picks which "coughN" sfx plays when the damp damages the player.
  Cmp::RandomInt m_cough_picker{ 1, Sys::GraveDampSystem::kCoughSfxCount };
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_UNIVERSITYAPPARATUSSYSTEM_HPP__
