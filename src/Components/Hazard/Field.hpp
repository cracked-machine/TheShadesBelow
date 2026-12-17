#ifndef SRC_COMPONENTS_HAZARD_FIELD_HPP__
#define SRC_COMPONENTS_HAZARD_FIELD_HPP__

namespace Game::Cmp::Hazard
{

//! @brief Base tag for an entity standing for one whole hazard field, e.g. one of the graveyard's two sinkholes.
//! The field's cells (see FieldCell) point back to it through FieldCell::field. A HazardFieldSystem iterates the
//! field entities of its type and grows each field separately, at most one cell per field per spread tick.
struct Field
{
};

//! @brief Tag for a sinkhole field entity, whose cells are Cmp::SinkholeCell.
struct SinkholeField : public Field
{
};

//! @brief Tag for a corruption field entity, whose cells are Cmp::CorruptionCell.
struct CorruptionField : public Field
{
};

} // namespace Game::Cmp::Hazard

#endif // SRC_COMPONENTS_HAZARD_FIELD_HPP__
