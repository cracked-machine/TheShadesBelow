#ifndef SRC_COMPONENTS_VILLAGE_SIGNPOSTPANEL_HPP__
#define SRC_COMPONENTS_VILLAGE_SIGNPOSTPANEL_HPP__

namespace Game::Cmp::Village
{

//! @brief Tags the non-blocking "sprite.village.university.sign.panel" drawn over a Cmp::Village::Signpost's post, on the
//! same cell. Sys::VillageSignpostSystem rotates it (Cmp::AbsoluteRotation, about the cell centre) to point toward the
//! player's current goal.
struct SignpostPanel
{
};

} // namespace Game::Cmp::Village

#endif // SRC_COMPONENTS_VILLAGE_SIGNPOSTPANEL_HPP__
