#ifndef SRC_COMPONENTS_PERSISTENT_CRYPTSHUFFLETIMEOUT_HPP__
#define SRC_COMPONENTS_PERSISTENT_CRYPTSHUFFLETIMEOUT_HPP__

#include <Components/Persistent/BasePersistentScalar.hpp>

namespace Game::Cmp::Persist
{

//! @brief Delay between each concentric obstacle in the bomb pattern being armed.
class CryptShuffleTimeout : public BasePersistentScalar<float>
{
public:
  //! @brief Construct with an initial timeout value and optional min/max bounds.
  //! @param value initial timeout value, in seconds
  //! @param min_value minimum allowed timeout value
  //! @param max_value maximum allowed timeout value
  CryptShuffleTimeout( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistentScalar<float>( value, min_value, max_value )
  {
  }

  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "CryptShuffleTimeout"
  [[nodiscard]] std::string class_name() const override { return "CryptShuffleTimeout"; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_CRYPTSHUFFLETIMEOUT_HPP__
