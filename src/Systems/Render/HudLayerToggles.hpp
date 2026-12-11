#ifndef SRC_SYSTEMS_RENDER_HUDLAYERTOGGLES_HPP__
#define SRC_SYSTEMS_RENDER_HUDLAYERTOGGLES_HPP__

#include <algorithm>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Game::Render
{

//! @brief Per-layer hidden flags for the HUD layout (res/ui/ui.json), set from the debug "HUD" panel
//! (DebugOverlaySystem) and read by HudOverlaySystem. Every layer starts visible.
class HudLayerToggles
{
public:
  //! @brief One (layer name, hidden) entry per layer.
  using Entry = std::pair<std::string, bool>;

  HudLayerToggles() = default;

  //! @brief Construct with every layer visible.
  //! @param layer_names The layout's Tiled layer names, see UiLayout::m_layers.
  explicit HudLayerToggles( const std::vector<std::string> &layer_names )
  {
    for ( const auto &name : layer_names ) { m_layers.emplace_back( name, false ); }
  }

  //! @brief Whether the named layer is hidden. Unknown layers are visible.
  [[nodiscard]] bool get_hidden( std::string_view layer ) const
  {
    const auto it = std::ranges::find( m_layers, layer, &Entry::first );
    return it != m_layers.end() and it->second;
  }

  //! @brief Hide or show the named layer. Unknown layers are ignored.
  void set_hidden( std::string_view layer, bool hidden )
  {
    const auto it = std::ranges::find( m_layers, layer, &Entry::first );
    if ( it != m_layers.end() ) it->second = hidden;
  }

  [[nodiscard]] auto begin() const { return m_layers.begin(); }
  [[nodiscard]] auto end() const { return m_layers.end(); }

private:
  //! @brief (layer name, hidden), in the layout's layer order.
  std::vector<Entry> m_layers;
};

} // namespace Game::Render

#endif // SRC_SYSTEMS_RENDER_HUDLAYERTOGGLES_HPP__
