#ifndef SRC_COMPONENTS_PERSISTENT_UNIVERSITYSECRETPASSAGEMAXCOUNT_HPP__
#define SRC_COMPONENTS_PERSISTENT_UNIVERSITYSECRETPASSAGEMAXCOUNT_HPP__

#include <Components/Persistent/BasePersistent.hpp>
namespace Game::Cmp::Persist
{

//! @brief Most secret passages placed through the university's walled-in space. See ProcGen::UniversityBuildingGenerator::add_secret_passages().
class UniversitySecretPassageMaxCount : public BasePersistent<int>
{
public:
  //! @brief Construct with an initial value and optional min/max bounds.
  //! @param value initial value
  //! @param min_value minimum allowed value
  //! @param max_value maximum allowed value
  UniversitySecretPassageMaxCount( int value = 0, int min_value = 0, int max_value = 0 )
      : BasePersistent<int>( value, min_value, max_value )
  {
  }
  //! @brief Get the class name used for persistence/registry lookup.
  //! @return std::string the class name "UniversitySecretPassageMaxCount"
  [[nodiscard]] std::string class_name() const override { return "UniversitySecretPassageMaxCount"; }
  //! @brief Get the human-readable detail/description text (currently unset).
  //! @return std::string empty detail string
  [[nodiscard]] const std::string get_detail() const override { return ""; }
};

} // namespace Game::Cmp::Persist

#endif // SRC_COMPONENTS_PERSISTENT_UNIVERSITYSECRETPASSAGEMAXCOUNT_HPP__
