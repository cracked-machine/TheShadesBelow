#ifndef SRC_SYSTEMS_STORES_APPARATUSSTORE_HPP__
#define SRC_SYSTEMS_STORES_APPARATUSSTORE_HPP__

#include <Components/University/ApparatusConfig.hpp>
#include <Systems/Stores/StoreKey.hpp>
#include <Systems/Stores/StoreSingleton.hpp>

#include <vector>

namespace Game::Sys
{

//! @brief Singleton store of the university apparatus types (Cmp::University::ApparatusConfig, keyed by apparatus id)
//!        loaded from res/json/apparatus.json.
class ApparatusStore : public StoreSingleton<ApparatusStore, Cmp::University::ApparatusConfig>
{
public:
  //! @brief Construct a new Apparatus Store object
  //! @param json_file_path Path of the JSON file to load; override to load a fixture (e.g. in tests).
  explicit ApparatusStore( std::filesystem::path json_file_path = "res/json/apparatus.json" );

  //! @brief The keys of every apparatus placed in the given lab type, sorted (so a seeded shuffle repeats).
  [[nodiscard]] std::vector<key_type> get_for_room( Cmp::University::ApparatusConfig::Room room ) const;

private:
  //! @brief Populates m_store from the JSON file.
  void init_store();
};

//! @brief Instantiated once in StoreSingleton.cpp; stops every includer compiling its own copy.
extern template class StoreSingleton<ApparatusStore, Cmp::University::ApparatusConfig>;

} // namespace Game::Sys

#endif // SRC_SYSTEMS_STORES_APPARATUSSTORE_HPP__
