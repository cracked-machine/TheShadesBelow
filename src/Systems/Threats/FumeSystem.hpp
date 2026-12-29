#ifndef SRC_SYSTEMS_THREATS_FUMESYSTEM_HPP__
#define SRC_SYSTEMS_THREATS_FUMESYSTEM_HPP__

#include <Components/Position.hpp>
#include <Components/Random.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <entt/entity/fwd.hpp>

// clang-format off
namespace Game::Events { template <typename FumeType> struct SpawnFumesEvent; }
// clang-format on

namespace Game::Sys
{

//! @brief Manages fume clouds (Cmp::FumeCloud): GraveDamp released by opened graves (Cmp::GraveDampCell) and steam
//! released by the university's mechanical apparatus (Cmp::University::SteamVapourCell), each started by an
//! Events::SpawnFumesEvent. A cloud starts over the event's area and spreads out around walls (Cmp::Wall,
//! Cmp::University::Wall) and closed room doors (Cmp::University::RoomDoor), but over obstacles, items and other hazards,
//! within its radius or bounds if set, on its own spread period. Its spread is also limited by time: each new cell lives
//! a little less than the one it spread from, and one with too little life left spreads no further. Its cells
//! (Cmp::FumeCell) despawn at the end of their lifetime, or when a door is closed over them, and the cloud with its last
//! one.
//! Damage is not dealt here: this system only advances each cloud's player/npc/plant ticks, and Sys::PlayerSystem,
//! Sys::NpcSystem and Sys::PlantSystem damage those standing in the cloud once their tick reaches the cloud's damage
//! interval.
//! Unlike HazardFieldSystem it never replaces the world tile: each cell is its own entity, drawn by Sprites::FumeShader.
class FumeSystem : public BaseSystem
{
public:
  //! @brief Construct a new Fume System object, connected to Events::SpawnFumesEvent for both fume types.
  //! @param reg
  //! @param window
  //! @param sound_bank
  FumeSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Set the world-tile lookup used to find walls and spread candidates, and resync the cell index with the
  //! current registry. Call whenever the scene (re)initialises its spatial maps.
  //! @param world_tile_sm World-tile lookup (see Scene::m_world_tile_sm).
  void init( const PathFinding::SpatialHashGridSharedPtr &world_tile_sm );

  //! @brief Age and despawn the cells, destroy the clouds left without any, spread the rest, and advance their damage
  //! ticks.
  //! @param dt Frame delta.
  void update( sf::Time dt );

private:
  //! @brief Handler for Events::SpawnFumesEvent: create the cloud, tagged FumeType, and seed one cell per grid cell of
  //! the event's area that holds no fumes yet.
  //! @tparam FumeType Cmp::GraveDampCell or Cmp::University::SteamVapourCell. Defined in the cpp, where the constructor
  //! connecting it for both is its only use.
  template <typename FumeType>
  void on_spawn_fumes( const Events::SpawnFumesEvent<FumeType> &event );

  //! @brief Create a fume cell, with the cloud's fume type marker.
  //! @param cell The grid cell it covers.
  //! @param cloud Its Cmp::FumeCloud entity.
  //! @param lifetime How long the cell lives.
  void add_cell( sf::Vector2i cell, entt::entity cloud, sf::Time lifetime );

  //! @brief Every cloud's spread period, let each of its active cells spread into its free cardinal neighbours within
  //! the cloud's radius and bounds, each with a 1-in-2 chance so the cloud's edge billows unevenly. A cell with no free
  //! neighbour left, or with too little lifetime left to pass on, stops spreading (FieldCell::active = false); one held
  //! back only by a closed room door stays active, to flow through once it is opened.
  //! @param dt Frame delta, accumulated into each cloud's since_spread.
  void spread( sf::Time dt );

  //! @brief Age every cell and destroy those that have reached their lifetime or sit under a closed room door, then
  //! destroy every cloud left without a cell.
  //! @param dt Frame delta.
  void age_and_despawn( sf::Time dt );

  //! @brief Advance every cloud's player/npc/plant damage ticks.
  //! @param dt Frame delta.
  void advance_damage_ticks( sf::Time dt );

  //! @brief Whether a fume cell already covers `pos`.
  //! @param pos A grid-aligned cell.
  bool has_fume_at( const Cmp::Position &pos ) const;

  //! @brief Whether the fumes may enter `pos`: it holds a world tile and no wall (Cmp::Wall, Cmp::University::Wall).
  //! @param pos A grid-aligned cell.
  bool is_open( const Cmp::Position &pos );

  //! @brief Clear m_field_sm and repopulate it from every Cmp::FumeCell in the registry.
  void rebuild_field_sm();

  //! @brief World-tile lookup, see init().
  PathFinding::SpatialHashGridWeakPtr m_world_tile_sm;

  //! @brief Spatial index of the fume cells, one bucket per grid cell.
  PathFinding::SpatialHashGrid m_field_sm;

  //! @brief 0 or 1: a candidate neighbour is taken on a 0, see spread().
  Cmp::RandomInt m_spread_picker{ 0, 1 };

  //! @brief Lifetime shaved off each newly spread cell, in seconds, so the cloud's edge thins out first.
  Cmp::RandomFloat m_lifetime_jitter{ 0.f, 1.5f };
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_THREATS_FUMESYSTEM_HPP__
