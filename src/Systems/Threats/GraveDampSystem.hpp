#ifndef SRC_SYSTEMS_THREATS_GRAVEDAMPSYSTEM_HPP__
#define SRC_SYSTEMS_THREATS_GRAVEDAMPSYSTEM_HPP__

#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <entt/entity/fwd.hpp>

// clang-format off
namespace Game::Events { struct SpawnGraveDampEvent; }
// clang-format on

namespace Game::Sys
{

//! @brief Manages GraveDamp: clouds of noxious fumes (Cmp::GraveDampCell) released by opened graves, see
//! Cmp::Grave::Consequence::Type::GRAVE_DAMP. A cloud starts over the grave, spreads out to
//! Cmp::Persist::GraveDampSpreadRadius cells around walls (but over obstacles, items and other hazards), and despawns
//! within Cmp::Persist::GraveDampDuration. Every second it takes Cmp::Persist::GraveDampPlayerDamage from the player
//! (with a red vignette flash and a cough) and Cmp::Persist::GraveDampPlantDamage from every plant (grass included)
//! standing in it; a plant it kills withers, see Events::PlantKilledEvent::Cause::GRAVE_DAMP. NPCs take damage once per cell entered
//! ("damage_from_hazard" "grave_damp" in npc.json).
//! Unlike HazardFieldSystem it never replaces the world tile: each cell is its own entity, drawn by
//! Sprites::GraveDampShader.
class GraveDampSystem : public BaseSystem
{
public:
  //! @brief Number of "coughN" sfx in res/json/audio.json.
  static constexpr int kCoughSfxCount = 5;

  //! @brief Construct a new GraveDamp System object, connected to Events::SpawnGraveDampEvent.
  //! @param reg
  //! @param window
  //! @param sound_bank
  GraveDampSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Set the world-tile lookup used to find walls and spread candidates, and resync the cell index with the
  //! current registry. Call whenever the scene (re)initialises its spatial maps.
  //! @param world_tile_sm World-tile lookup (see Scene::m_world_tile_sm).
  void init( const PathFinding::SpatialHashGridSharedPtr &world_tile_sm );

  //! @brief Age, spread and despawn the clouds, then damage the NPCs entering them and, every second, the player and
  //! plants standing in them.
  //! @param dt Frame delta.
  void update( sf::Time dt );

private:
  //! @brief Handler for Events::SpawnGraveDampEvent: seed one cell per grid cell of the event's area.
  //! @param event
  void on_spawn_grave_damp( const Events::SpawnGraveDampEvent &event );

  //! @brief Create a GraveDamp cell at `cell_pos`.
  //! @param cell_pos Top-left of the grid cell, in world pixels.
  //! @param origin Centre of the grave that released the cloud.
  //! @param lifetime How long the cell lives.
  void add_cell( sf::Vector2f cell_pos, sf::Vector2f origin, sf::Time lifetime );

  //! @brief Every Cmp::Persist::GraveDampSpreadPeriod, let each active cell spread into its free cardinal neighbours
  //! within the spread radius, each with a 1-in-2 chance so the cloud's edge billows unevenly. A cell with no free
  //! neighbour left stops spreading (FieldCell::active = false).
  //! @param dt Frame delta, accumulated into m_spread_timer.
  void spread( sf::Time dt );

  //! @brief Age every cell and destroy those that have reached their lifetime.
  //! @param dt Frame delta.
  void age_and_despawn( sf::Time dt );

  //! @brief Damage tick: take `damage` health from a living, grounded player standing in the gas, flash the red
  //! vignette (Cmp::Player::TookDamage) and play a random "coughN" sfx. At zero health they
  //! suffocate (Cmp::Player::Mortality::State::SUFFOCATED).
  //! @param damage Cmp::Persist::GraveDampPlayerDamage.
  void damage_player( int damage );

  //! @brief Damage tick: take `damage` health from every plant (grass included) standing in the gas. A plant taken to
  //! zero health is killed with Events::PlantKilledEvent::Cause::GRAVE_DAMP: it drops its destroy_action reward and its
  //! spawned NPCs die with it.
  //! @param damage Cmp::Persist::GraveDampPlantDamage.
  void damage_plants( int damage );

  //! @brief Whether any grid cell `rect` overlaps holds a GraveDamp cell.
  //! @param rect World-space bounds, e.g. the player's position or a plant's multiblock.
  bool overlaps_damp( const sf::FloatRect &rect ) const;

  //! @brief Whether a GraveDamp cell already covers `pos`.
  //! @param pos A grid-aligned cell.
  bool has_damp_at( const Cmp::Position &pos ) const;

  //! @brief Whether the gas may enter `pos`: it holds a world tile and no wall.
  //! @param pos A grid-aligned cell.
  bool is_open( const Cmp::Position &pos );

  //! @brief Clear m_field_sm and repopulate it from every Cmp::GraveDampCell in the registry.
  void rebuild_field_sm();

  //! @brief Gameplay time since the last spread tick.
  sf::Time m_spread_timer{ sf::Time::Zero };

  //! @brief Gameplay time since the last damage tick.
  sf::Time m_dmg_timer{ sf::Time::Zero };

  //! @brief Picks which of the "cough1".."cough5" sfx plays.
  Cmp::RandomInt m_cough_picker{ 1, kCoughSfxCount };

  //! @brief World-tile lookup, see init().
  PathFinding::SpatialHashGridWeakPtr m_world_tile_sm;

  //! @brief Spatial index of the GraveDamp cells, one bucket per grid cell.
  PathFinding::SpatialHashGrid m_field_sm;

  //! @brief 0 or 1: a candidate neighbour is taken on a 0, see spread().
  Cmp::RandomInt m_spread_picker{ 0, 1 };

  //! @brief Lifetime shaved off each newly spread cell, in seconds, so the cloud's edge thins out first.
  Cmp::RandomFloat m_lifetime_jitter{ 0.f, 1.5f };
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_THREATS_GRAVEDAMPSYSTEM_HPP__
