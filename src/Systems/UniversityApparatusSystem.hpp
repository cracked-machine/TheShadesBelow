#ifndef SRC_SYSTEMS_UNIVERSITYAPPARATUSSYSTEM_HPP__
#define SRC_SYSTEMS_UNIVERSITYAPPARATUSSYSTEM_HPP__

#include <Components/Random.hpp>
#include <Components/University/ApparatusConfig.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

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
//!          damage interval (the first at once) damages the player and NPCs. Its "effect" decides how:
//!          - "lightning": everyone in its room is struck by a bolt from it (Factory::Lightning::create_strike()), an
//!            NPC taken to zero health dying via Events::DestroyNpcEvent. With no one there, the bolt hits a random
//!            cell of the room, and a desk on that cell is destroyed, bursting into shards
//!            (Cmp::Particle::FurnitureExplosionParticleSprite) that hurt the player and NPCs.
//!          - "steam": it releases steam vapour (Events::SpawnFumesEvent<Cmp::University::SteamVapourCell>) that
//!            spreads out from it through its room, and on through any open door, until it thins out after the run;
//!            closed doors and walls hold it back. Sys::FumeSystem runs the cloud, and
//!            Sys::PlayerSystem / Sys::NpcSystem damage those standing in it, with this apparatus's damage.
//!          After the activation duration it is IDLE again and its lever resets, so it can be pulled again. Each sfx is
//!          one shared sound, played while any apparatus needs it.
class UniversityApparatusSystem : public BaseSystem
{
public:
  //! @brief Construct a new UniversityApparatusSystem object
  UniversityApparatusSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Set the scene-owned grids that desks destroyed by lightning are synced to.
  //! @param npc_navmesh Generic NPC navmesh: a destroyed desk's cell is added to it.
  //! @param reserved_sm Scene structures: desks are found in it, and destroyed ones removed from it.
  void init( const PathFinding::SpatialHashGridSharedPtr &npc_navmesh, const PathFinding::SpatialHashGridSharedPtr &reserved_sm );

  //! @brief Advance every apparatus, see the class details.
  void update( sf::Time dt );

  //! @brief Stop every sfx the apparatus are playing, e.g. on leaving the scene.
  void stop_sounds();

private:
  //! @brief Shake the apparatus; start it once the warmup duration is up.
  void update_warmup( entt::entity apparatus_entt, Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config );

  //! @brief Shake the apparatus and, with lightning, strike the room every damage interval; stop once the activation
  //!        duration is up.
  void update_active( entt::entity apparatus_entt, Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config );

  //! @brief Jitter the apparatus by a phase's shake.
  //! @param progress How far through the phase it is, in [0, 1].
  void shake(
      entt::entity apparatus_entt, const Cmp::University::ApparatusConfig &config, const Cmp::University::ApparatusConfig::Shake &shake,
      float progress
  );

  //! @brief WARMUP -> ACTIVE: show the overlay, and strike the room (lightning) or release the steam.
  void activate( entt::entity apparatus_entt, Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config );

  //! @brief ACTIVE -> IDLE: stop shaking, hide the overlay, and reset the lever.
  void deactivate( entt::entity apparatus_entt, Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config );

  //! @brief Release the apparatus's steam over it (Events::SpawnFumesEvent<Cmp::University::SteamVapourCell>): it fills
  //!        the room and spreads on through any open door (closed doors and walls stop it), for as long as its lifetime
  //!        lets it: thick until the run ends, then thinning out over Sprites::FumeShaderBase::kFadeOut, edge first.
  //!        It damages as the apparatus's "damage" says, see Sys::FumeSystem.
  void release_steam( entt::entity apparatus_entt, const Cmp::University::ApparatusConfig &config );

  //! @brief Lightning damage tick: damage the player and the NPCs in the apparatus's room, with a bolt arcing from the
  //!        apparatus to each of them, or to a random spot in the room if no one is there (see strike_furniture()).
  void strike_room( entt::entity apparatus_entt, const Cmp::University::Apparatus &apparatus_cmp, const Cmp::University::ApparatusConfig &config );

  //! @brief A bolt hit `cell` directly: if a desk stands there, it bursts into shards and is destroyed
  //!        (Factory::University::destroy_desk()).
  //! @param cell The struck cell, in grid cells.
  void strike_furniture( sf::Vector2i cell );

  //! @brief Damage the player, if `is_hit` says their position is hit, with the damage sfx.
  //! @return The player's centre if they were hit.
  std::optional<sf::Vector2f>
  damage_player( const std::function<bool( const sf::FloatRect & )> &is_hit, const Cmp::University::ApparatusConfig &config );

  //! @brief Set the apparatus's drawing offset: its sprite sheet's "render_offset" plus `shake`.
  void set_render_offset( entt::entity apparatus_entt, const Cmp::University::ApparatusConfig &config, sf::Vector2f shake );

  //! @brief Loop the sfx in `wanted`, and stop those playing that no longer are.
  void play_sounds( const std::set<std::string> &wanted );

  //! @brief Generic NPC navmesh, see init().
  PathFinding::SpatialHashGridWeakPtr m_npc_navmesh;
  //! @brief Scene structures, see init().
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;
  //! @brief The looping sfx being played, see play_sounds().
  std::set<std::string> m_playing;
  //! @brief Shake direction per frame, in [-1, 1].
  Cmp::RandomFloat m_shake{ -1.f, 1.f };
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_UNIVERSITYAPPARATUSSYSTEM_HPP__
