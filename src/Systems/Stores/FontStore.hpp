#ifndef SRC_SYSTEMS_STORES_FONTSTORE_HPP__
#define SRC_SYSTEMS_STORES_FONTSTORE_HPP__

#include <Components/FontFamily.hpp>
#include <Systems/Stores/StoreKey.hpp>
#include <Systems/Stores/StoreSingleton.hpp>

#include <array>
#include <tuple>
#include <unordered_map>

struct ImFont;

namespace Game::Sys
{

//! @brief Singleton store of font families (Cmp::FontFamily, keyed by role, e.g. "font.default") loaded from
//!        res/json/fonts.json. Owned by the Engine rather than Sys::Store, since fonts are needed before the
//!        systems exist (loading and error screens, ImGui's font atlas).
//!        Also owns each family's fonts in the ImGui font atlas: ImGui 1.91 rasterises a font at one pixel size, so every
//!        style is baked at a few sizes and get_imgui_font() picks the one to scale down from.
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

  //! @brief Pixel sizes every style of every family is baked into the ImGui font atlas at, smallest first. Text drawn
  //!        larger than the biggest is upscaled, so blurry.
  static constexpr std::array<float, 4> kImGuiBakedPx{ 20.f, 40.f, 80.f, 128.f };

  //! @brief Size ImGui widget text (tables, tabs, labels) is drawn at when nothing scales it.
  static constexpr float kImGuiDefaultPx = kImGuiBakedPx.front();

  //! @brief Bake every style of every family at each of kImGuiBakedPx into the current ImGui context's font atlas, after
  //!        ImGui's default font so other panels keep their look, and rebuild the atlas texture.
  //! @note Must be called after ImGui::SFML::Init (and after every re-Init, which creates a new context and atlas), once
  //!       io.FontGlobalScale has been set: each font cancels that scale so it is drawn at exactly its baked size.
  //! @throws std::runtime_error if the store is not initialized.
  static void load_imgui_fonts();

  //! @brief The baked ImGui font of a family's style to draw at `px`: the smallest baked size that is at least `px` (or the
  //!        largest), so ImDrawList::AddText( font, px, ... ) only scales it down and stays sharp.
  //! @param key The family, e.g. "font.default"
  //! @param style The style within the family
  //! @param px The size the text will be drawn at, in pixels
  //! @return The font, or ImGui's current font if load_imgui_fonts() has not loaded one.
  //! @throws std::runtime_error if the store is not initialized.
  [[nodiscard]] static ImFont *get_imgui_font( const key_type &key, Cmp::FontStyle style, float px );

private:
  //! @brief Populates m_store from the JSON file.
  void init_store();

  //! @brief One family's baked ImGui fonts, indexed [FontStyle][kImGuiBakedPx index]; nullptr where loading failed.
  using ImGuiFontTable = std::array<std::array<ImFont *, kImGuiBakedPx.size()>, std::tuple_size_v<decltype( Cmp::FontFamily::paths )>>;

  //! @brief The fonts baked by load_imgui_fonts(). Owned by the current ImGui context's font atlas.
  std::unordered_map<key_type, ImGuiFontTable> m_imgui_fonts;
};

//! @brief Draws ImGui text in the current window with a family's style at `px` until destroyed: pushes
//!        FontStore::get_imgui_font() and sets the window font scale to `px` over its baked size, then restores the
//!        window's previous scale and pops the font.
//! @note Only use inside a window (between Begin/End or BeginChild/EndChild), and destroy it before that window ends. In a
//!       child window ImGui also multiplies by the parent window's font scale.
class ScopedImGuiFont
{
public:
  //! @brief Push the font and scale the current window's text to `px`.
  //! @param key The family, e.g. "font.default"
  //! @param style The style within the family
  //! @param px The size to draw the text at, in pixels
  ScopedImGuiFont( const FontStore::key_type &key, Cmp::FontStyle style, float px );

  //! @brief Restore the window's previous font scale and pop the font.
  ~ScopedImGuiFont();

  ScopedImGuiFont( const ScopedImGuiFont & ) = delete;
  ScopedImGuiFont( ScopedImGuiFont && ) = delete;
  ScopedImGuiFont &operator=( const ScopedImGuiFont & ) = delete;
  ScopedImGuiFont &operator=( ScopedImGuiFont && ) = delete;

private:
  //! @brief The window's font scale before this was constructed.
  float m_prev_window_scale;
};

//! @brief Instantiated once in StoreSingleton.cpp; stops every includer compiling its own copy.
extern template class StoreSingleton<FontStore, Cmp::FontFamily>;

} // namespace Game::Sys

#endif // SRC_SYSTEMS_STORES_FONTSTORE_HPP__
