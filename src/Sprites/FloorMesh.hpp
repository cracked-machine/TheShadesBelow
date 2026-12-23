#ifndef SRC_SPRITES_FLOORMESH_HPP__
#define SRC_SPRITES_FLOORMESH_HPP__

#include <SceneControl/SmartPointers.hpp>
#include <Systems/Stores/StoreKey.hpp>

#include <SFML/Graphics/Drawable.hpp>
#include <SFML/Graphics/Vertex.hpp>
#include <SFML/System/Vector2.hpp>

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
  //! @param include If set, only the cells (in grid cells) it accepts get a tile, e.g. to floor a scene's corridors and
  //! rooms with different sheets.
  //! @param tile_for If set, the sheet's sprite index (in [0, sprite count)) for a cell, e.g. one per room; a cell it gives
  //! none for gets a random tile.
  FloorMesh(
      const PathFinding::SpatialHashGrid &void_sm, const Scene::SceneDataSharedPtr &scene_data, const Sys::SpriteKey &sheet_key,
      const std::function<bool( sf::Vector2i )> &include = {}, const std::function<std::optional<std::size_t>( sf::Vector2i )> &tile_for = {}
  );

  //! @brief Remove the floor tile under the given world position, e.g. where a sinkhole opened. No-op if there is none.
  //! @param pos World-space position, snapped to the grid.
  void remove_tile( sf::Vector2f pos );

  //! @brief Draw the whole floor with the sheet's texture.
  void draw( sf::RenderTarget &target, sf::RenderStates states ) const override;

private:
  //! @brief Six vertices (two triangles) per floor tile, the first being the tile's top-left corner.
  std::vector<sf::Vertex> m_mesh;
  //! @brief spritesheets.json sheet the tiles were picked from; supplies the texture when drawn.
  Sys::SpriteKey m_sheet_key;
};

} // namespace Game::Sprites

#endif // SRC_SPRITES_FLOORMESH_HPP__
