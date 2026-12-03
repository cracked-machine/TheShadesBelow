#ifndef SRC_CMPS_PLANT_ACTIVEPROXIMITY_HPP__
#define SRC_CMPS_PLANT_ACTIVEPROXIMITY_HPP__

namespace Game::Cmp::Plant
{

//! @brief Tags a Cmp::PlantMultiBlock root whose proximity_action does something (stats, toxidrome, side effects, reward
//! or wear). Most plants, e.g. all grass, have the default no-op action, so the per-frame proximity loops
//! (Sys::PlayerSystem::apply_plant_proximity_modifiers, Sys::NpcSystem::check_plant_kill_npc/check_plant_damage_npc)
//! iterate only tagged plants. Set at creation by Factory::Plant::tag_active_proximity().
struct ActiveProximity
{
};

} // namespace Game::Cmp::Plant

#endif // SRC_CMPS_PLANT_ACTIVEPROXIMITY_HPP__
