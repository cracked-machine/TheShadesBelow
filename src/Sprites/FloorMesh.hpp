#ifndef SRC_SPRITES_FLOORMESH_HPP__
#define SRC_SPRITES_FLOORMESH_HPP__

#include <SceneControl/SmartPointers.hpp>
#include <Systems/Stores/StoreKey.hpp>

#include <SFML/Graphics/Drawable.hpp>
#include <SFML/Graphics/Vertex.hpp>
#include <SFML/System/Vector2.hpp>
#include <entt/entity/fwd.hpp>

#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

namespace Game::PathFinding
{
class SpatialHashGrid;
}

namespace Game::Sprites
{

//! @brief Which cells of the university a FloorMesh floors, and how it picks their tiles.
enum class FloorType {
  //! @brief The main rooms (every Cmp::University::Room but the utility rooms, and Cmp::University::ObjectiveRoom): one
  //!        tile throughout each room, its doorways to other rooms included.
  UniversityMainRoom,
  //! @brief The utility rooms (Cmp::University::UtilityRoom): one tile throughout each room, as for the main rooms.
  UniversityUtilityRoom,
  //! @brief The corridors and the doorways onto them (see Utils::University::is_corridor_floor()): a random tile per cell.
  UniversityCorridor,
  //! @brief The secret passages (Cmp::University::SecretPassage), under their doors too (see
  //!        Utils::University::is_secret_passage_floor()): a random tile per cell.
  UniversitySecretPassage,
};

//! @brief The whole floor of a scene as one static mesh, drawn in a single call.
//! @details Each non-void map cell gets one tile picked at random (honouring `weights`), or as the caller chooses, from a
//! spritesheets.json sheet. Batching keeps the floor to one z-order queue entry and one draw call, rather than one sprite per cell.
class FloorMesh : public sf::Drawable
{
public:
  //! @brief Z-order the floor entity is drawn at: below everything else in the world.
  static constexpr float kZOrder = -16.f;

  //! @brief Build the floor mesh: one weighted-random tile per non-void map cell.
  //! @param void_sm Cells with anything in this grid are left without floor.
  //! @param scene_data Scene whose map size the floor covers.
  //! @param sheet_key spritesheets.json sheet the floor tiles are picked from, e.g. "sprite.crypt.floor".
  FloorMesh( const PathFinding::SpatialHashGrid &void_sm, const Scene::SceneDataSharedPtr &scene_data, const Sys::SpriteKey &sheet_key );

  //! @brief Build the floor mesh for one part of the university building: only the cells of that type get a tile. Walls,
  //!        hidden fill and empty space get none.
  //! @param void_sm Cells with anything in this grid are left without floor.
  //! @param scene_data Scene whose map size the floor covers.
  //! @param sheet_key spritesheets.json sheet the floor tiles are picked from, e.g. "sprite.university.floor.corridor".
  //! @param type Which cells are floored, and how their tiles are picked.
  //! @param reg Registry holding the university's structures.
  //! @param building_sm The university's building grid, see Utils::University.
  FloorMesh(
      const PathFinding::SpatialHashGrid &void_sm, const Scene::SceneDataSharedPtr &scene_data, const Sys::SpriteKey &sheet_key, FloorType type,
      const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm
  );

  //! @brief Remove the floor tile under the given world position, e.g. where a sinkhole opened. No-op if there is none.
  //! @param pos World-space position, snapped to the grid.
  void remove_tile( sf::Vector2f pos );

  //! @brief Draw the whole floor with the sheet's texture.
  void draw( sf::RenderTarget &target, sf::RenderStates states ) const override;

private:
  //! @brief Lay a tile in each non-void map cell for which `gets_tile` is true (every cell, if unset).
  //! @param tile_for If set, the sheet's sprite index for a cell, e.g. one per room; a cell it gives none for gets a
  //!        random tile.
  void build(
      const PathFinding::SpatialHashGrid &void_sm, const Scene::SceneDataSharedPtr &scene_data, const std::function<bool( sf::Vector2i )> &gets_tile,
      const std::function<std::optional<std::size_t>( sf::Vector2i )> &sprite_index_at
  );

  //! @brief Six vertices (two triangles) per floor tile, the first being the tile's top-left corner.
  std::vector<sf::Vertex> m_mesh;
  //! @brief spritesheets.json sheet the tiles were picked from; supplies the texture when drawn.
  Sys::SpriteKey m_sheet_key;
};

} // namespace Game::Sprites

#endif // SRC_SPRITES_FLOORMESH_HPP__
