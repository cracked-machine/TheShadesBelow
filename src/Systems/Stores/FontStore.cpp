#include <Systems/Stores/FontStore.hpp>
#include <Utils/JsonDeserializer.hpp>

#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

#include <array>
#include <format>
#include <stdexcept>
#include <utility>

namespace Game::Sys
{

namespace
{

//! @brief fonts.json key of each style, indexed by Cmp::FontStyle.
constexpr std::array<const char *, 4> kStyleKeys{ "regular", "bold", "italic", "bold_italic" };

//! @brief Read one fonts.json entry. Throws on a missing style or a font file that does not exist.
Cmp::FontFamily make_family( const nlohmann::json &j )
{
  Cmp::FontFamily family;
  for ( std::size_t idx = 0; idx < kStyleKeys.size(); ++idx )
  {
    std::filesystem::path path = j.at( kStyleKeys.at( idx ) ).get<std::string>();
    if ( not std::filesystem::exists( path ) )
    {
      throw std::runtime_error( std::format( "{} font '{}' not found", kStyleKeys.at( idx ), path.string() ) );
    }
    family.paths.at( idx ) = std::move( path );
  }
  return family;
}

} // namespace

FontStore::FontStore( std::filesystem::path json_file_path )
    : StoreSingleton<FontStore, Cmp::FontFamily>( std::move( json_file_path ) )
{
  init_store();
  SPDLOG_DEBUG( "FontStore initialized" );
}

const std::filesystem::path &FontStore::get_path( const key_type &key, Cmp::FontStyle style ) { return instance().get( key ).path( style ); }

void FontStore::init_store()
{
  nlohmann::json json = Utils::JsonDeserializer::load_json_file( m_json_file_path );
  for ( const auto &[key, value] : json.items() )
  {
    try
    {
      m_store.emplace( key_type( key ), make_family( value ) );
    } catch ( const std::exception &e )
    {
      throw std::runtime_error( std::format( "{}: {}: {}", m_json_file_path.string(), key, e.what() ) );
    }
    SPDLOG_DEBUG( "Loaded font family: {}", key );
  }
  SPDLOG_DEBUG( "Font store loaded with {} entries", m_store.size() );
}

} // namespace Game::Sys
