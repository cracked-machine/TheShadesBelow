#ifndef SRC_SYSTEMS_STORES_FONTSTORE_HPP__
#define SRC_SYSTEMS_STORES_FONTSTORE_HPP__

#include <Components/FontFamily.hpp>
#include <Systems/Stores/StoreKey.hpp>
#include <Systems/Stores/StoreSingleton.hpp>

namespace Game::Sys
{

//! @brief Singleton store of font families (Cmp::FontFamily, keyed by role, e.g. "font.default") loaded from
//!        res/json/fonts.json. Owned by the Engine rather than Sys::Store, since fonts are needed before the
//!        systems exist (loading and error screens, ImGui's font atlas).
class FontStore : public StoreSingleton<FontStore, Cmp::FontFamily>
{
public:
  //! @brief Construct a new Font Store object
  //! @param json_file_path Path of the JSON file to load; override to load a fixture (e.g. in tests).
  //! @throws std::runtime_error if a family is missing a style or a font file does not exist.
  explicit FontStore( std::filesystem::path json_file_path = "res/json/fonts.json" );

  //! @brief Path of one style of a font family.
  //! @param key The family, e.g. "font.default"
  //! @param style The style within the family
  //! @throws std::runtime_error if the store is not initialized or the family is not in it.
  [[nodiscard]] static const std::filesystem::path &get_path( const key_type &key, Cmp::FontStyle style = Cmp::FontStyle::REGULAR );

private:
  //! @brief Populates m_store from the JSON file.
  void init_store();
};

//! @brief Instantiated once in StoreSingleton.cpp; stops every includer compiling its own copy.
extern template class StoreSingleton<FontStore, Cmp::FontFamily>;

} // namespace Game::Sys

#endif // SRC_SYSTEMS_STORES_FONTSTORE_HPP__
