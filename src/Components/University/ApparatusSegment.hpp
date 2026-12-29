#ifndef SRC_COMPONENTS_UNIVERSITY_APPARATUSSEGMENT_HPP__
#define SRC_COMPONENTS_UNIVERSITY_APPARATUSSEGMENT_HPP__

namespace Game::Cmp::University
{

//! @brief One grid cell of an apparatus (Cmp::University::ApparatusMultiBlock), for collision detection.
class ApparatusSegment
{
public:
  //! @brief Construct a segment with the given initial collision mask state.
  //! @param collision_mask Whether the cell blocks.
  ApparatusSegment( bool collision_mask )
      : m_collision_mask( collision_mask )
  {
  }

  //! @brief Whether the cell blocks.
  [[nodiscard]] bool isCollisionMask() const
  {
    return m_collision_mask;
  }
  //! @brief Set whether the cell blocks.
  void set_collision_mask( bool collision_mask )
  {
    m_collision_mask = collision_mask;
  }

private:
  //! @brief Whether the cell blocks.
  bool m_collision_mask{ true };
};

} // namespace Game::Cmp::University

#endif // SRC_COMPONENTS_UNIVERSITY_APPARATUSSEGMENT_HPP__
