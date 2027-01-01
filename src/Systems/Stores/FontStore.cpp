#include <Systems/Stores/FontStore.hpp>
#include <Utils/JsonDeserializer.hpp>

#include <imgui-SFML.h>
#include <imgui.h>
#include <imgui_internal.h>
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

void FontStore::load_imgui_fonts()
{
  FontStore &store = instance();
  // a re-Init gives a new atlas, so any fonts from the last one are gone
  store.m_imgui_fonts.clear();
  ImGuiIO &io = ImGui::GetIO();
  for ( const auto &[key, family] : store.m_store )
  {
    ImGuiFontTable &table = store.m_imgui_fonts[key];
    for ( std::size_t style_idx = 0; style_idx < family.paths.size(); ++style_idx )
    {
      const std::string path = family.paths.at( style_idx ).string();
      for ( std::size_t px_idx = 0; px_idx < kImGuiBakedPx.size(); ++px_idx )
      {
        ImFont *font = io.Fonts->AddFontFromFileTTF( path.c_str(), kImGuiBakedPx.at( px_idx ) );
        if ( not font )
        {
          SPDLOG_ERROR( "Failed to load the ImGui font {} at {}px", path, kImGuiBakedPx.at( px_idx ) );
          continue;
        }
        // cancel the global scale applied to every font, so this one draws at exactly the size it was baked at
        font->Scale = 1.f / io.FontGlobalScale;
        table.at( style_idx ).at( px_idx ) = font;
      }
    }
  }
  if ( not ImGui::SFML::UpdateFontTexture() ) { SPDLOG_ERROR( "Failed to update the ImGui font texture" ); }
}

ImFont *FontStore::get_imgui_font( const key_type &key, Cmp::FontStyle style, float px )
{
  const FontStore &store = instance();
  const auto it = store.m_imgui_fonts.find( key );
  if ( it == store.m_imgui_fonts.end() ) return ImGui::GetFont();
  // the smallest baked size at least as big as `px`, so the text is only ever scaled down
  ImFont *best = nullptr;
  const auto &sizes = it->second.at( std::to_underlying( style ) );
  for ( std::size_t idx = 0; idx < sizes.size(); ++idx )
  {
    if ( not sizes.at( idx ) ) continue;
    best = sizes.at( idx );
    if ( kImGuiBakedPx.at( idx ) >= px ) break;
  }
  return best ? best : ImGui::GetFont();
}

ScopedImGuiFont::ScopedImGuiFont( const FontStore::key_type &key, Cmp::FontStyle style, float px )
    : m_prev_window_scale( ImGui::GetCurrentWindow()->FontWindowScale )
{
  ImFont *font = FontStore::get_imgui_font( key, style, px );
  ImGui::PushFont( font );
  // FontSize is the size the font was baked at
  ImGui::SetWindowFontScale( px / font->FontSize );
}

ScopedImGuiFont::~ScopedImGuiFont()
{
  ImGui::SetWindowFontScale( m_prev_window_scale );
  ImGui::PopFont();
}

} // namespace Game::Sys
