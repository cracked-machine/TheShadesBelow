#ifndef SRC_COMPONENTS_PERSISTENT_STARTINGFEAR_HPP__
#define SRC_COMPONENTS_PERSISTENT_STARTINGFEAR_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>
namespace Game::Cmp::Persist
{

//! @brief The player's fear at the start of the game and at the start of every new level.
//! See Factory::Player::create_player and Utils::Player::reset_stats_to_starting.
class StartingFear : public BasePersistentScalar<int>
{
public:
  //! @brief Construct with an initial fear value and optional min/max bounds.
  //! @param value initial fear value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  StartingFear( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistentScalar<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "StartingFear"
  [[nodiscard]] std::string class_name() const override { return "StartingFear"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_STARTINGFEAR_HPP__
