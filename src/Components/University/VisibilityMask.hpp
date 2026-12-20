#ifndef SRC_COMPONENTS_UNIVERSITY_VISIBILITYMASK_HPP__
#define SRC_COMPONENTS_UNIVERSITY_VISIBILITYMASK_HPP__

#include <Components/Village/VisibilityMask.hpp>

#include <SFML/Graphics/PrimitiveType.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <vector>

namespace Game::Cmp::University
{

//! @brief Black cells hiding every university region (Cmp::University::RoomLayout) the player is not in: the other rooms, and
//! the corridors and antechambers while the player is in a room.
//! @details Plain geometry like Cmp::Village::VisibilityMask, at the same z-order. Rebuilt every frame by
//!          Sys::VisibilityMaskRenderSystem::update().
struct VisibilityMask
{
  //! @brief Same as the village mask: just below NightStatic, so torchlight is drawn over the mask.
  static constexpr float kZOrder{ Cmp::Village::VisibilityMask::kZOrder };
  //! @brief Seconds for a room to fade in or out.
  static constexpr float kFadeSeconds{ Cmp::Village::VisibilityMask::kFadeSeconds };

  //! @brief How visible each region is, indexed by Cmp::University::RoomLayout::room_at() (kNetwork, then the room numbers):
  //! 0 fully hidden, 1 fully shown.
  std::vector<float> room_visibility;
  //! @brief False until the first update, which skips the fade so nothing is briefly revealed.
  bool initialised{ false };
  //! @brief The masked cells, in world pixels.
  sf::VertexArray vertices{ sf::PrimitiveType::Triangles };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_VISIBILITYMASK_HPP__
