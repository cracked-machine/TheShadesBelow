#ifndef SRC_COMPONENTS_VILLAGE_VISIBILITYMASK_HPP__
#define SRC_COMPONENTS_VILLAGE_VISIBILITYMASK_HPP__

#include <SFML/Graphics/PrimitiveType.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <entt/entity/entity.hpp>

namespace Game::Cmp::Village
{

//! @brief Black cells hiding village building interiors while the player is outside, and everything else while inside.
//! @details Plain geometry rather than a shader sprite, so it is unaffected by Cmp::SceneSettings::Shaders.
//!          Rebuilt every frame by Sys::VisibilityMaskRenderSystem::update().
struct VisibilityMask
{
  //! @brief Just below NightStatic (see Factory::Shader::add_night_static), so torchlight is drawn over the mask.
  static constexpr float kZOrder{ 39000.f };
  //! @brief Seconds to cross-fade between the outside and inside masks.
  static constexpr float kFadeSeconds{ 0.2f };

  //! @brief 0 is fully the outside mask, 1 is fully the inside mask.
  float inside_fraction{ 0.f };
  //! @brief The building the player is in, or was last in (kept for the fade out).
  entt::entity building{ entt::null };
  //! @brief False until the first update, which skips the fade so nothing is briefly revealed.
  bool initialised{ false };
  //! @brief The masked cells, in world pixels.
  sf::VertexArray vertices{ sf::PrimitiveType::Triangles };
};

} // namespace Game::Cmp::Village

#endif // SRC_COMPONENTS_VILLAGE_VISIBILITYMASK_HPP__
