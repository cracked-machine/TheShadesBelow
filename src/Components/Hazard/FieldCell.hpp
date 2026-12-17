#ifndef SRC_COMPONENTS_HAZARD_FIELDCELL_HPP__
#define SRC_COMPONENTS_HAZARD_FIELDCELL_HPP__

#include <entt/entity/entity.hpp>

namespace Game::Cmp::Hazard
{

//! @brief Base component for a single cell of a hazardous terrain field (see CorruptionCell, SinkholeCell).
struct FieldCell
{
  //! @brief polymorphic destructor for derived classes
  virtual ~FieldCell() = default;

  //! @brief Whether this cell is active. Active hazard fields can cause adjacent obstacles to become hazard
  //! fields; inactive hazard fields are inner hazard fields and can be skipped by the spread algorithm.
  bool active{ true };

  //! @brief The field entity (see Cmp::Hazard::Field) this cell belongs to; only that field spreads from it. Null for
  //! cells without field entities (Cmp::GraveDampCell). If the field entity is destroyed while the cell lives, the
  //! cell is orphaned: it still harms whoever stands in it but never spreads again (HazardFieldSystem logs a warning).
  //! The full entity id, version included, is kept, so a recycled id never adopts the orphan.
  entt::entity field{ entt::null };
};

} // namespace Game::Cmp::Hazard

#endif // SRC_COMPONENTS_HAZARD_FIELDCELL_HPP__
