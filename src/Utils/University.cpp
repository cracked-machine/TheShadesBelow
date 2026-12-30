#include <Utils/University.hpp>

#include <Components/Position.hpp>
#include <Components/University/Apparatus.hpp>
#include <Components/University/CorridorBlock.hpp>
#include <Components/University/ObjectiveRoom.hpp>
#include <Components/University/Room.hpp>
#include <Components/University/RoomDoor.hpp>
#include <Components/University/SecretPassage.hpp>
#include <Components/University/Wall.hpp>
#include <Components/Wall.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>

#include <entt/entity/registry.hpp>

#include <algorithm>

namespace Game::Utils::University
{

namespace
{

//! @brief Whether any entity in the cell's bucket of the building grid passes `accept`.
template <typename Accept>
bool any_at( const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell, Accept accept )
{
  const Cmp::Position pos( Grid::cell_to_px( cell ), Constants::kGridSizePxF );
  return std::ranges::any_of( building_sm.bucket_at( pos ), accept );
}

} // namespace

entt::entity structure_at( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell )
{
  const Cmp::Position pos( Grid::cell_to_px( cell ), Constants::kGridSizePxF );
  for ( const entt::entity e : building_sm.bucket_at( pos ) )
  {
    if ( reg.valid( e ) and reg.any_of<Cmp::University::CorridorBlock, Cmp::University::Room, Cmp::University::ObjectiveRoom, Cmp::University::SecretPassage>( e ) ) { return e; }
  }
  return entt::null;
}

entt::entity floor_structure_at( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell )
{
  const entt::entity structure = structure_at( reg, building_sm, cell );
  if ( structure != entt::null ) return structure;

  const auto in_doorway = [&]( const Cmp::University::StructureBase::Doorway &doorway ) { return doorway.cells.contains( cell ); };
  entt::entity owner = entt::null;
  for ( const auto &[room_entt, room] : reg.view<Cmp::University::Room>().each() )
  {
    if ( not std::ranges::any_of( room.doorways, in_doorway ) ) continue;
    if ( owner == entt::null or room.id < reg.get<Cmp::University::Room>( owner ).id ) owner = room_entt;
  }
  if ( owner != entt::null ) return owner;
  for ( const auto &[room_entt, room] : reg.view<Cmp::University::ObjectiveRoom>().each() )
  {
    if ( std::ranges::any_of( room.doorways, in_doorway ) ) return room_entt;
  }
  return entt::null;
}

bool fades_together( const entt::registry &reg, entt::entity structure )
{
  return reg.valid( structure ) and reg.all_of<Cmp::University::CorridorBlock>( structure );
}

bool has_cap_at( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell )
{
  // a cap shares its wall's Position and is drawn one cell higher, so a cap drawn over `cell` is held at the cell below
  const sf::Vector2i cap_cell = cell + sf::Vector2i{ 0, 1 };
  return any_at( building_sm, cap_cell, [&]( entt::entity e ) { return reg.valid( e ) and reg.all_of<Cmp::University::WallCap>( e ); } );
}

bool is_scene_wall_at( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell )
{
  return any_at( building_sm, cell, [&]( entt::entity e ) { return reg.valid( e ) and reg.all_of<Cmp::Wall>( e ); } );
}

bool is_doorway_at( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell )
{
  if ( structure_at( reg, building_sm, cell ) != entt::null ) return false;
  return not any_at( building_sm, cell, [&]( entt::entity e ) { return reg.valid( e ) and reg.any_of<Cmp::University::Wall, Cmp::Wall>( e ); } );
}

bool is_objective_at( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell )
{
  const entt::entity structure = structure_at( reg, building_sm, cell );
  if ( structure != entt::null and reg.all_of<Cmp::University::ObjectiveRoom>( structure ) ) return true;
  for ( const auto &[room_entt, room] : reg.view<Cmp::University::ObjectiveRoom>().each() )
  {
    if ( std::ranges::any_of( room.doorways, [&]( const auto &door ) { return door.cells.contains( cell ); } ) ) return true;
  }
  return false;
}

entt::entity closed_room_door_at( const entt::registry &reg, sf::Vector2f px )
{
  const sf::Vector2i cell = Grid::px_to_cell( px );
  for ( const auto &[door_entt, door_cmp, door_pos_cmp] : reg.view<Cmp::University::RoomDoor, Cmp::Position>().each() )
  {
    if ( not door_cmp.open and Grid::px_to_cell( door_pos_cmp.position ) == cell ) return door_entt;
  }
  return entt::null;
}

bool is_corridor( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell )
{
  const entt::entity structure = structure_at( reg, building_sm, cell );
  return structure != entt::null and reg.all_of<Cmp::University::CorridorBlock>( structure );
}

bool is_corridor_floor( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell )
{
  if ( is_corridor( reg, building_sm, cell ) ) return true;

  const auto onto_corridor = [&]( const Cmp::University::StructureBase::Doorway &doorway )
  { return doorway.cells.contains( cell ) and is_corridor( reg, building_sm, cell + doorway.outward ); };
  for ( const auto &[room_entt, room] : reg.view<Cmp::University::Room>().each() )
  {
    if ( std::ranges::any_of( room.doorways, onto_corridor ) ) return true;
  }
  for ( const auto &[room_entt, room] : reg.view<Cmp::University::ObjectiveRoom>().each() )
  {
    if ( std::ranges::any_of( room.doorways, onto_corridor ) ) return true;
  }
  return false;
}

bool is_secret_passage_floor( const entt::registry &reg, const PathFinding::SpatialHashGrid &building_sm, sf::Vector2i cell )
{
  return any_at( building_sm, cell, [&]( entt::entity e ) { return reg.valid( e ) and reg.all_of<Cmp::University::SecretPassage>( e ); } );
}

bool in_apparatus_room( const entt::registry &reg, const Cmp::University::Apparatus &apparatus, const sf::FloatRect &rect )
{
  const auto *room_cmp = reg.try_get<Cmp::University::Room>( apparatus.room );
  if ( not room_cmp ) return false;
  return rect.findIntersection( Grid::cell_to_px( static_cast<const sf::IntRect &>( *room_cmp ) ) ).has_value();
}

} // namespace Game::Utils::University
