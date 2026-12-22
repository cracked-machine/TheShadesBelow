#ifndef SRC_COMPONENTS_UNIVERSITY_VISIBILITYMASK_HPP__
#define SRC_COMPONENTS_UNIVERSITY_VISIBILITYMASK_HPP__

#include <Components/Village/VisibilityMask.hpp>

#include <SFML/Graphics/PrimitiveType.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <entt/entity/entity.hpp>

#include <unordered_map>

namespace Game::Cmp::University
{

//! @brief Black cells hiding every university structure the player is not in (see Utils::University): the other rooms, and
//! the corridors and antechambers while the player is in a room.
//! @details Plain geometry like Cmp::Village::VisibilityMask, at the same z-order. Rebuilt every frame by
//!          Sys::VisibilityMaskRenderSystem::update().
struct VisibilityMask
{
  //! @brief Same as the village mask: just below NightStatic, so torchlight is drawn over the mask.
  static constexpr float kZOrder{ Cmp::Village::VisibilityMask::kZOrder };
  //! @brief Seconds for a room to fade in or out.
  static constexpr float kFadeSeconds{ Cmp::Village::VisibilityMask::kFadeSeconds };

  //! @brief How visible each room is, keyed by its Cmp::University::Room or Cmp::University::ObjectiveRoom entity:
  //! 0 fully hidden, 1 fully shown.
  std::unordered_map<entt::entity, float> room_visibility;
  //! @brief How visible the corridors and antechambers are, which fade together (see Utils::University::fades_together()):
  //! 0 fully hidden, 1 fully shown.
  float corridor_visibility{ 0.f };
  //! @brief False until the first update, which skips the fade so nothing is briefly revealed.
  bool initialised{ false };
  //! @brief The masked cells, in world pixels.
  sf::VertexArray vertices{ sf::PrimitiveType::Triangles };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_VISIBILITYMASK_HPP__
