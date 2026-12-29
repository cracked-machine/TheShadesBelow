#ifndef SRC_UTILS_HAZARDCONTACT_HPP__
#define SRC_UTILS_HAZARDCONTACT_HPP__

#include <Components/Hazard/FumeCell.hpp>
#include <Components/Health.hpp>
#include <Components/Npc/HazardContact.hpp>
#include <Components/Npc/HazardDamage.hpp>
#include <Components/Npc/Npc.hpp>
#include <Components/Position.hpp>
#include <Events/DestroyNpcEvent.hpp>
#include <Systems/Render/RenderSystem.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <entt/entity/registry.hpp>
#include <entt/signal/dispatcher.hpp>

#include <utility>
#include <vector>

namespace Game::Utils::Hazard
{

//! @brief Damage NPCs standing on `CellType` hazard cells by their "damage_from_hazard" (npc.json) entry for `kind`,
//! once per cell entered (see Cmp::Npc::HazardContact). An NPC taken to zero health dies via Events::DestroyNpcEvent.
//! Only NPCs inside the current world view are checked.
//! @tparam CellType The hazard cell component, e.g. Cmp::SinkholeCell or Cmp::FumeCell.
//! @tparam Tags Further components a cell must have to count, e.g. Cmp::GraveDampCell to leave out other fumes.
//! @param reg The entt registry.
//! @param event_queue The systems event queue, used to trigger Events::DestroyNpcEvent.
//! @param kind Which "damage_from_hazard" entry this hazard deals.
template <typename CellType, typename... Tags>
void damage_npcs_entering( entt::registry &reg, entt::dispatcher &event_queue, Cmp::Npc::HazardKind kind )
{
  auto hazard_view = reg.view<CellType, Cmp::Position, Tags...>();
  const auto view_bounds = Utils::calculate_view_bounds( Sys::RenderSystem::get_world_view() );

  // collect first: the damage and destroy events touch these storages
  std::vector<entt::entity> left_hazard;
  std::vector<std::pair<entt::entity, entt::entity>> entered; // NPC, hazard cell
  for ( auto [npc_entt, npc_cmp, npc_pos_cmp, npc_health_cmp] : reg.view<Cmp::Npc::NPC, Cmp::Position, Cmp::Health>().each() )
  {
    // optimization
    if ( not Utils::is_visible_in_view( view_bounds, npc_pos_cmp ) ) continue;
    // an NPC the hazard can't hurt ("damage_from_hazard" in npc.json) ignores it
    if ( npc_cmp.damage_from_hazard.get( kind ) <= 0 ) continue;

    const auto *contact_cmp = reg.try_get<Cmp::Npc::HazardContact<CellType>>( npc_entt );
    entt::entity overlapped = entt::null;
    bool still_on_contact_cell = false;
    for ( auto hazard_entt : hazard_view )
    {
      const auto &hazard_pos_cmp = hazard_view.template get<Cmp::Position>( hazard_entt );
      if ( not npc_pos_cmp.findIntersection( hazard_pos_cmp ) ) continue;
      if ( contact_cmp and contact_cmp->cell == hazard_entt )
        still_on_contact_cell = true;
      else if ( overlapped == entt::null )
        overlapped = hazard_entt;
    }
    // damage is dealt once per cell entered: a cell the NPC is already on, and last took damage from, doesn't count
    if ( overlapped != entt::null and not still_on_contact_cell ) { entered.emplace_back( npc_entt, overlapped ); }
    else if ( overlapped == entt::null and not still_on_contact_cell and contact_cmp ) { left_hazard.push_back( npc_entt ); }
  }

  for ( auto npc_entt : left_hazard )
  {
    reg.remove<Cmp::Npc::HazardContact<CellType>>( npc_entt );
  }
  for ( const auto &[npc_entt, hazard_entt] : entered )
  {
    reg.emplace_or_replace<Cmp::Npc::HazardContact<CellType>>( npc_entt, hazard_entt );
    const int damage = reg.get<Cmp::Npc::NPC>( npc_entt ).damage_from_hazard.get( kind );
    if ( Utils::Player::apply_damage( reg, npc_entt, static_cast<float>( damage ) ) )
    {
      event_queue.trigger( Events::DestroyNpcEvent( npc_entt ) );
      SPDLOG_DEBUG( "NPC {} killed by a hazard field", static_cast<int>( npc_entt ) );
    }
  }
}

//! @brief Whether `rect` stands in a fume cloud: any of the cloud's cells (Cmp::FumeCell) covers a grid cell `rect`
//! overlaps (edges that only touch don't count).
//! @param reg The entt registry.
//! @param rect World-space bounds, e.g. the player's position or a plant's multiblock.
//! @param cloud The Cmp::FumeCloud entity.
inline bool in_fume_cloud( entt::registry &reg, const sf::FloatRect &rect, entt::entity cloud )
{
  const sf::IntRect cells = Utils::Grid::px_to_cells( rect );
  for ( auto [fume_entt, fume_cmp, fume_pos_cmp] : reg.view<Cmp::FumeCell, Cmp::Position>().each() )
  {
    if ( fume_cmp.field == cloud and cells.contains( Utils::Grid::px_to_cell( fume_pos_cmp.getCenter() ) ) ) return true;
  }
  return false;
}

} // namespace Game::Utils::Hazard

#endif // SRC_UTILS_HAZARDCONTACT_HPP__
