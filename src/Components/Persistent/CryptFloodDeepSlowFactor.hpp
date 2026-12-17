#ifndef SRC_COMPONENTS_PERSISTENT_CRYPTFLOODDEEPSLOWFACTOR_HPP__
#define SRC_COMPONENTS_PERSISTENT_CRYPTFLOODDEEPSLOWFACTOR_HPP__

#include <Components/Persistent/BasePersistent.hpp>
namespace Game::Cmp::Persist
{

//! @brief Multiplier applied to the movement speed of the player and NPCs while they wade through deep water
//! (Cmp::Crypt::FloodDepth::HIGH) in the Flooded crypt, see Utils::get_flood_speed_multiplier().
class CryptFloodDeepSlowFactor : public BasePersistent<float>
{
public:
  //! @brief Construct a new CryptFloodDeepSlowFactor object.
  //! @param value Initial modifier value.
  //! @param min_value Minimum allowed modifier value.
  //! @param max_value Maximum allowed modifier value.
  CryptFloodDeepSlowFactor( float value = 0.f, float min_value = 0.f, float max_value = 0.f )
      : BasePersistent<float>( value, min_value, max_value )
  {
  }
  //! @brief Returns the class name used for identification and JSON serialization.
  //! @return std::string The class name.
  [[nodiscard]] std::string class_name() const override { return "CryptFloodDeepSlowFactor"; }
  //! @brief Returns the display detail string for this setting (currently unused/empty).
  //! @return std::string The detail string.
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_CRYPTFLOODDEEPSLOWFACTOR_HPP__
