#ifndef SRC_COMPONENTS_PERSISTENT_RESETTUTORIAL_HPP__
#define SRC_COMPONENTS_PERSISTENT_RESETTUTORIAL_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief Settings menu request to show all "once" tooltips again.
//! @note Sys::TooltipOverlaySystem clears Cmp::Persist::TooltipsSeen when this is true, then sets it back to false.
class ResetTutorial : public BasePersistentScalar<bool>
{
public:
  //! @brief Construct the reset tutorial setting.
  //! @param value Initial state of the reset request.
  ResetTutorial( bool value = false )
      : BasePersistentScalar<bool>( value )
  {
  }
  //! @brief Returns the unique registry identifier for this persistent setting.
  [[nodiscard]] std::string class_name() const override { return "ResetTutorial"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_RESETTUTORIAL_HPP__
