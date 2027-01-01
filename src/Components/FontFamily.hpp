#ifndef SRC_COMPONENTS_FONTFAMILY_HPP__
#define SRC_COMPONENTS_FONTFAMILY_HPP__

#include <array>
#include <cstdint>
#include <filesystem>
#include <utility>

namespace Game::Cmp
{

//! @brief A style of a font family, indexing FontFamily::paths.
enum class FontStyle : std::uint8_t
{
  REGULAR,
  BOLD,
  ITALIC,
  BOLD_ITALIC,
};

//! @brief The font file of each style of one font family, loaded from res/json/fonts.json by Sys::FontStore.
//! Holds paths only: SFML (Cmp::Font) and ImGui (AddFontFromFileTTF) each open the file themselves.
struct FontFamily
{
  //! @brief Path of each style's font file, indexed by FontStyle.
  std::array<std::filesystem::path, 4> paths;

  //! @brief Path of the given style's font file.
  [[nodiscard]] const std::filesystem::path &path( FontStyle style ) const { return paths.at( std::to_underlying( style ) ); }
};

} // namespace Game::Cmp

#endif // SRC_COMPONENTS_FONTFAMILY_HPP__
