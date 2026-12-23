#ifndef SRC_COMPONENTS_UNIVERSITY_ROOM_HPP__
#define SRC_COMPONENTS_UNIVERSITY_ROOM_HPP__

#include <Components/University/StructureBase.hpp>

#include <cstddef>

namespace Game::Cmp::University
{

//! @brief A generated room of the university building: a rectangle with its own wall ring, placed by
//!        Sys::ProcGen::UniversityBuildingGenerator.
//! @details The rectangle is the interior; outline() adds the wall ring. Its doorways are the centre cells of the sides
//!          that face a corridor, each closed (or not) by a Cmp::University::RoomDoor. What kind of room it is, is given
//!          by a tag on the same entity: Cmp::University::ElectricalLab, Cmp::University::MechanicalLab,
//!          Cmp::University::AdminOffice (the main rooms) or Cmp::University::UtilityRoom.
class Room : public StructureBase
{
public:
  //! @brief Construct a room covering the given interior.
  //! @param id The room's id: its index among the generated rooms, from 0.
  //! @param interior The interior, in grid cells.
  Room( std::size_t id, sf::IntRect interior )
      : StructureBase( interior ),
        id( id )
  {
  }

  //! @brief The room's id: its index among the generated rooms, from 0.
  std::size_t id{ 0 };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_ROOM_HPP__
