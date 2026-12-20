#ifndef SRC_SYSTEMS_PROCGEN_VILLAGEPROPGENERATOR_HPP__
#define SRC_SYSTEMS_PROCGEN_VILLAGEPROPGENERATOR_HPP__

#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

// clang-format off
namespace Game::Cmp::Village { class Building; }
// clang-format on

namespace Game::Sys::ProcGen
{

//! @brief Decorates the village: furniture inside every building and props scattered over the open ground.
//! @details furnish_buildings() puts a table, a fireplace and a rug (each only where it fits) in the centre of every
//!          Cmp::Village::Building, inset two cells from its walls, then lines the inner walls with wall items: storage
//!          (Cmp::Village::Storage, always holding gold, opened with E or smashed like a pot), smashable pots (Cmp::LootContainer, dropping health or repair
//!          like the graveyard pots) or furniture (Cmp::Village::Furniture, holding nothing). A one-cell walkway is kept around every piece, the cells inside
//!          each doorway stay clear, and every blocking piece stays reachable from the doorways.
//!          scatter_exterior() scatters straight fence lines ("sprite.village.wall.ext", blocking obstacles) and 2x2
//!          barrels/haybales/crates (Cmp::Village::PropMultiBlock) over open ground, each a cell clear of the others,
//!          keeping a strip beside every path clear for the signposts and the horse.
//!          Call both after the buildings and pathways, before the navmeshes are built, so these pick up the blocking cells.
class VillagePropGenerator : public BaseSystem
{
public:
  //! @brief Construct a new VillagePropGenerator object
  VillagePropGenerator( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
      : BaseSystem( reg, window, sound_bank )
  {
  }

  //! @brief Set the scene-owned grids.
  //! @param reserved_sm Scene structures: props avoid them, and every prop is added to it.
  //! @param item_sm Ground world items: exterior props avoid them.
  //! @param world_tile_sm World tile lookup: multiblock segments are made from the world tiles under them.
  void init( const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &item_sm,
             const PathFinding::SpatialHashGridSharedPtr &world_tile_sm );

  //! @brief Furnish every village building: centre pieces, then storage/pots/furniture along the inner walls.
  void furnish_buildings();

  //! @brief Scatter up to Cmp::Persist::VillageFenceLineCount fence lines over open ground, then exterior props with
  //! Cmp::Persist::VillageExteriorPropChance per free 2x2 patch.
  //! @param map_grid_size Map size in grid cells.
  void scatter_exterior( sf::Vector2u map_grid_size );

private:
  //! @brief Exterior props keep this many cells away from any path, leaving room for signposts and the 2x2 horse.
  static constexpr int kPathMargin{ 2 };
  //! @brief Exterior props keep this many cells away from building footprints.
  static constexpr int kBuildingMargin{ 1 };
  //! @brief Exterior props keep this many cells away from the player start and NPCs (e.g. Dr Knox).
  static constexpr int kSpawnMargin{ 2 };
  //! @brief Fence line length range, in cells.
  static constexpr int kFenceMinLength{ 3 };
  //! @brief See kFenceMinLength.
  static constexpr int kFenceMaxLength{ 8 };
  //! @brief Random placement attempts per requested fence line before giving up.
  static constexpr int kFenceAttemptsPerLine{ 50 };
  //! @brief Centre pieces are inset this many cells from the walls: a ring for storage plus a walkway.
  static constexpr int kCentreInset{ 2 };

  //! @brief Furnish one building, see furnish_buildings().
  void furnish( const Cmp::Village::Building &building );

  //! @brief Create a multiblock prop (table, rug or exterior prop) with its top-left at `cell`.
  //! @param interior True inside a building: its floor cells are already reserved, so the factory must not check them.
  void add_prop( sf::Vector2i cell, const Sprites::SpriteSheet &ss, bool interior );

  //! @brief Create a 1x1 blocking interior item (storage, furniture or fireplace) at `cell`; returns its entity.
  entt::entity add_blocking_item( sf::Vector2i cell, const Sprites::SpriteSheet &ss, std::size_t variant, bool animated );

  //! @brief Make the world tile at `cell` a blocking fence obstacle showing `sprite_index` of `ss`.
  void add_fence( sf::Vector2i cell, const Sprites::SpriteSheet &ss, std::size_t sprite_index );

  //! @brief Create a smashable Cmp::LootContainer at `cell`; returns its entity.
  entt::entity add_loot_container( sf::Vector2i cell, const Sprites::SpriteSheet &ss );

  //! @brief Create a smashable pot at `cell`: a plain Cmp::LootContainer, broken by Sys::LootSystem.
  void add_pot( sf::Vector2i cell, const Sprites::SpriteSheet &ss );

  //! @brief Create a storage item at `cell`: a Cmp::LootContainer tagged Cmp::Village::Storage, opened by Sys::VillageStorageSystem.
  void add_storage( sf::Vector2i cell, const Sprites::SpriteSheet &ss );

  //! @brief Get the world tile entity at a grid cell, creating one if the cell has none.
  entt::entity world_tile_at( sf::Vector2i cell );

  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_item_sm;
  //! @brief See init().
  PathFinding::SpatialHashGridWeakPtr m_world_tile_sm;
};

} // namespace Game::Sys::ProcGen

#endif // SRC_SYSTEMS_PROCGEN_VILLAGEPROPGENERATOR_HPP__
