#ifndef SRC_COMPONENTS_VILLAGE_SIGNPOST_HPP__
#define SRC_COMPONENTS_VILLAGE_SIGNPOST_HPP__

namespace Game::Cmp::Village
{

//! @brief Tags a blocking signpost post ("sprite.village.university.sign.post") beside a village pathway. Its pointer is a
//! separate Cmp::Village::SignpostPanel entity on the same cell, rotated toward the university, then the horse. Placed by
//! Sys::VillageSignpostSystem once Dr Knox has gone in.
struct Signpost
{
};

} // namespace Game::Cmp::Village

#endif // SRC_COMPONENTS_VILLAGE_SIGNPOST_HPP__
