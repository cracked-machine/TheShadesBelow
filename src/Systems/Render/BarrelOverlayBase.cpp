#include <Sprites/SpriteSheet.hpp>
#include <Systems/Render/BarrelOverlayBase.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Constants.hpp>

#include <format>
#include <imgui.h>
#include <stdexcept>

namespace Game::Sys
{

namespace
{
//! @brief The layout of one barrel slot.
constexpr const char *kSlotLayout = "res/ui/barrel_slot.json";
//! @brief The panel drawn behind a barrel row.
constexpr const char *kPanelLayout = "res/ui/barrel_panel.json";

} // namespace

BarrelOverlayBase::BarrelOverlayBase( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseOverlaySystem( reg, window, sound_bank ),
      m_slot_layout( std::make_unique<Render::UiLayout>( kSlotLayout ) ),
      m_panel_layout( std::make_unique<Render::UiLayout>( kPanelLayout ) )
{
  // check up front, so a broken layout fails at startup rather than drawing a wrong row
  // the panel's only outline is the one stretched to fit, so it can be renamed freely in Tiled
  if ( const std::size_t count = m_panel_layout->m_outlines.size(); count != 1 )
  {
    throw std::runtime_error( std::format( "Expected exactly one ui_outline in {}, found {}", kPanelLayout, count ) );
  }
  if ( m_slot_layout->m_outlines.empty() ) { throw std::runtime_error( std::format( "No ui_outline in {}", kSlotLayout ) ); }
  // each part's icon is named by its sprite; the icon's own sprite_type is only the placeholder shown in Tiled
  const Cmp::Cart::Barrel empty_barrel;
  for ( std::size_t part_idx = 0; part_idx < Cmp::Cart::Barrel::size(); ++part_idx )
  {
    m_part_icon_idx.at( part_idx ) = find_element_index( m_slot_layout->m_icons, empty_barrel.name( part_idx ), "ui_icon", kSlotLayout );
  }
}

sf::Vector2f BarrelOverlayBase::panel_padding( float scale ) const
{
  return ( m_panel_layout->design_size() - m_slot_layout->design_size() ) * scale / 2.f;
}

sf::Vector2f BarrelOverlayBase::barrel_row_size( std::size_t barrel_count, float scale ) const
{
  const sf::Vector2f slot_size = m_slot_layout->design_size() * scale;
  const sf::Vector2f padding = panel_padding( scale );
  return { ( slot_size.x * static_cast<float>( barrel_count ) ) + ( 2.f * padding.x ), slot_size.y + ( 2.f * padding.y ) };
}

void BarrelOverlayBase::draw_barrel_row( std::span<const Cmp::Cart::Barrel> barrels, sf::Vector2f top_left, float scale,
                                         std::optional<BarrelProgress> progress )
{
  draw_panel( sf::FloatRect( top_left, barrel_row_size( barrels.size(), scale ) ), scale );

  const float slot_width = m_slot_layout->design_size().x * scale;
  sf::Vector2f slot_origin = top_left + panel_padding( scale );
  for ( std::size_t barrel_idx = 0; barrel_idx < barrels.size(); ++barrel_idx )
  {
    draw_barrel_slot( barrels[barrel_idx], barrel_idx, slot_origin, scale, progress );
    slot_origin.x += slot_width;
  }
}

void BarrelOverlayBase::draw_barrel_slot( const Cmp::Cart::Barrel &barrel, std::size_t barrel_idx, sf::Vector2f slot_origin, float scale,
                                          std::optional<BarrelProgress> progress )
{
  m_slot_layout->sync_to_scale( scale, slot_origin );
  render_outlines_imgui( *m_slot_layout );

  const bool this_barrel = progress and barrel_idx == progress->barrel;
  for ( std::size_t part_idx = 0; part_idx < Cmp::Cart::Barrel::size(); ++part_idx )
  {
    if ( not barrel.has( part_idx ) ) { continue; }

    const auto &icon = m_slot_layout->m_icons.at( m_part_icon_idx.at( part_idx ) );
    const Sys::SpriteKey part_sprite( icon.name );
    render_icon( part_sprite, 0, icon.rect.position, icon.scale );
    if ( not progress ) { continue; }

    const sf::FloatRect rect( icon.rect.position, sprite_size( part_sprite, icon.scale ) );
    const bool counted = barrel_idx < progress->barrel or ( this_barrel and ( progress->whole_barrel or part_idx < progress->slot ) );
    const bool current = this_barrel and not progress->whole_barrel and part_idx == progress->slot;
    if ( counted ) { dim_rect( rect ); }
    else if ( current ) { highlight_rect( rect, scale ); }
  }

  if ( this_barrel and progress->whole_barrel ) { highlight_rect( sf::FloatRect( slot_origin, m_slot_layout->design_size() * scale ), scale ); }
}

void BarrelOverlayBase::draw_panel( const sf::FloatRect &rect, float scale )
{
  // the panel is authored at (0, 0): this places it at the rectangle and scales its border. Then stretch the panel
  // outline to the rectangle; this is redone every draw, so it never outlives a resync.
  m_panel_layout->sync_to_scale( scale, rect.position );
  m_panel_layout->m_outlines.front().rect = rect;
  render_outlines_imgui( *m_panel_layout );
}

void BarrelOverlayBase::dim_rect( const sf::FloatRect &rect )
{
  ImGui::GetWindowDrawList()->AddRectFilled( rect.position, rect.position + rect.size, IM_COL32( 0, 0, 0, kDimAlpha ) );
}

void BarrelOverlayBase::highlight_rect( const sf::FloatRect &rect, float scale, sf::Color colour )
{
  const ImVec2 top_left = rect.position;
  const ImVec2 bottom_right = rect.position + rect.size;
  ImGui::GetWindowDrawList()->AddRectFilled( top_left, bottom_right, IM_COL32( colour.r, colour.g, colour.b, kHighlightFillAlpha ) );
  ImGui::GetWindowDrawList()->AddRect( top_left, bottom_right, IM_COL32( colour.r, colour.g, colour.b, 255 ), 0.f, 0, kLineWidth * scale );
}

sf::Vector2f BarrelOverlayBase::sprite_size( const Sys::SpriteKey &sprite, float scale )
{
  try
  {
    return Sys::SpriteStore::instance().get( sprite ).sprite_size() * scale;
  } catch ( const std::out_of_range & )
  {
    return Constants::kGridSizePxF * scale;
  }
}

} // namespace Game::Sys
