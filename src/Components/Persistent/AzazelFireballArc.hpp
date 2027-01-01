#ifndef SRC_COMPONENTS_PERSISTENT_AZAZELFIREBALLARC_HPP__
#define SRC_COMPONENTS_PERSISTENT_AZAZELFIREBALLARC_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Downwards acceleration (world px/s^2) bending Azazel's fireballs into an arc. Zero shoots them straight.
struct AzazelFireballArc : public BasePersistentScalar<float>
{
  //! @brief Construct with an initial acceleration and optional min/max bounds.
  //! @param value initial acceleration, in world px/s^2
  //! @param min_value minimum allowed acceleration
  //! @param max_value maximum allowed acceleration
  AzazelFireballArc( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "AzazelFireballArc"
  [[nodiscard]] std::string class_name() const override { return "AzazelFireballArc"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_AZAZELFIREBALLARC_HPP__
