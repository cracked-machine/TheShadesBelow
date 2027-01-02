#include <Components/Player/LevelDepth.hpp>
#include <Components/Player/Wealth.hpp>
#include <Systems/Render/LevelCompleteOverlaySystem.hpp>
#include <Systems/Stores/FontStore.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Player.hpp>

#include <algorithm>
#include <cstdint>
#include <format>
#include <imgui-SFML.h>
#include <imgui.h>
#include <stdexcept>
#include <string>
#include <vector>

namespace Game::Sys
{

namespace
{
//! @brief The level complete layout file.
constexpr const char *kLayoutFile = "res/ui/levelcomplete.json";

//! @brief Top-left of label text drawn at a layout label's position. Tiled point y is the text baseline; the text's top
//! is about a font size above it (see GrimoireOverlaySystem::render_page_label()).
sf::Vector2f label_text_pos( const Render::UiLayout::Label &label )
{
  return label.rect.position - sf::Vector2f{ 0.f, static_cast<float>( label.font_size ) };
}

//! @brief Begin a two-column (caption, value) ImGui table, each column sized to fit its text and spaced apart by
//! `column_padding` either side. Call ImGui::EndTable() when this returns true.
//! @param id ImGui table id.
//! @param column_padding Horizontal cell padding, in window pixels.
//! @return Whether the table is open, as ImGui::BeginTable().
bool begin_caption_value_table( const char *id, float column_padding )
{
  // the table keeps the cell padding it began with, so it can be popped straight away
  ImGui::PushStyleVar( ImGuiStyleVar_CellPadding, ImVec2( column_padding, ImGui::GetStyle().CellPadding.y ) );
  const bool open = ImGui::BeginTable( id, 2, ImGuiTableFlags_SizingFixedFit );
  ImGui::PopStyleVar();
  if ( not open ) { return false; }
  ImGui::TableSetupColumn( "Caption", ImGuiTableColumnFlags_WidthFixed );
  ImGui::TableSetupColumn( "Value", ImGuiTableColumnFlags_WidthFixed );
  return true;
}
} // namespace

LevelCompleteOverlaySystem::LevelCompleteOverlaySystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BarrelOverlayBase( reg, window, sound_bank ),
      m_layout( std::make_unique<Render::UiLayout>( kLayoutFile ) )
{
  // resolved up front, so a broken layout fails at startup rather than on reaching the level complete screen
  m_title_idx = find_element_index( m_layout->m_labels, "title_lbl", "ui_label", kLayoutFile );
  m_continue_idx = find_element_index( m_layout->m_labels, "continue_txt", "ui_label", kLayoutFile );
  m_wealth_idx = find_element_index( m_layout->m_labels, "wealth_txt", "ui_label", kLayoutFile );
  m_table_item_idx = find_element_index( m_layout->m_icons, "table_icon", "ui_icon", kLayoutFile );
  m_barrels_idx = find_element_index( m_layout->m_icons, "cart_icon", "ui_icon", kLayoutFile );
  m_inventory_idx = find_element_index( m_layout->m_icons, "inventory_icon", "ui_icon", kLayoutFile );
  m_tally_table_idx = find_element_index( m_layout->m_tables, "tally_table", "ui_table", kLayoutFile );
  for ( const auto &[key, caption] : m_layout->m_tables.at( m_tally_table_idx ).rows )
  {
    if ( not tally_value( TallyCounts{}, key ) )
    {
      throw std::runtime_error( std::format( "Unknown 'tally_table' row key '{}' in {}", key, kLayoutFile ) );
    }
  }
}

void LevelCompleteOverlaySystem::render( sf::Time dt, const Screen &screen )
{
  const float scale = Render::UiLayout::ui_scale( m_window.getSize() );
  m_layout->sync_to( m_window.getSize() );

  // this scene has no OverlayArbitrationSystem frame, so pump our own. ImGui asserts on a zero delta time.
  ImGui::SFML::Update( m_window, std::max( dt, sf::microseconds( 1 ) ) );
  begin_overlay_window( "##level_tally" );

  render_labels( screen.show_continue );
  render_tally_table( screen.counts, screen.tally_pulse );
  render_wealth();
  if ( screen.table_item ) { render_table_item( *screen.table_item, screen.table_highlight ); }

  // each section hangs from the top-left of its layout rect, under its caption, and grows rightwards
  if ( not screen.barrels.empty() )
  {
    sf::Vector2f top_left = m_layout->m_icons.at( m_barrels_idx ).rect.position;
    top_left.y += render_caption( "Barrels", top_left, scale );
    draw_barrel_row( screen.barrels, top_left, scale, screen.barrel_progress );
  }

  // the inventory section is always shown: with nothing to count it shows the player's empty slots instead
  {
    sf::Vector2f top_left = m_layout->m_icons.at( m_inventory_idx ).rect.position;
    top_left.y += render_caption( "Inventory", top_left, scale );
    const bool any_icons = std::ranges::any_of( screen.icon_rows, []( const IconRow &row ) { return not row.icons.empty(); } );
    if ( any_icons ) { render_icon_rows( screen.icon_rows, top_left, scale ); }
    else { render_empty_slots( Utils::Player::get_inventory_slot_count( reg() ), top_left, scale ); }
  }

  end_overlay_window();
  ImGui::SFML::Render( m_window );
}

void LevelCompleteOverlaySystem::render_labels( bool show_continue )
{
  const float outline = kTextOutline * m_layout->scale();
  const auto draw_label = [this, outline]( std::size_t label_idx, std::string_view text )
  {
    const auto &label = m_layout->m_labels.at( label_idx );
    draw_text( text, static_cast<float>( label.font_size ), label_text_pos( label ), sf::Color::White, to_text_align( label.align ), sf::Color::Black,
               outline );
  };

  const unsigned int depth = Utils::Player::get_level_depth( reg() ).get_count();
  const bool final_depth = Utils::Player::is_final_level_depth( reg() );

  draw_label( m_title_idx, final_depth ? std::format( "Final Level {} Complete!", depth ) : std::format( "Level {} Complete!", depth ) );
  if ( show_continue ) { draw_label( m_continue_idx, final_depth ? "Press <R> key to return to the title" : "Press <R> key to continue" ); }
}

void LevelCompleteOverlaySystem::render_wealth()
{
  const auto &label = m_layout->m_labels.at( m_wealth_idx );
  const sf::Vector2f top_left = label_text_pos( label );
  ImGui::SetCursorScreenPos( ImVec2( top_left.x, top_left.y ) );
  ImGui::PushID( label.name.c_str() );
  // the layout's font size is already UI-scaled
  Sys::ScopedImGuiFont wealth_font( "font.default", Cmp::FontStyle::REGULAR, static_cast<float>( label.font_size ) );
  ImGui::PushStyleColor( ImGuiCol_Text, ImVec4( 1.f, 1.f, 1.f, 1.f ) );
  // laid out like the tally table: caption, gap, value
  if ( begin_caption_value_table( "##wealth", kTallyColumnPadding * m_layout->scale() ) )
  {
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex( 0 );
    ImGui::TextUnformatted( "Player wealth" );
    ImGui::TableSetColumnIndex( 1 );
    ImGui::TextUnformatted( std::to_string( Utils::Player::get_wealth( reg() ).wealth ).c_str() );
    ImGui::EndTable();
  }
  ImGui::PopStyleColor();
  ImGui::PopID();
}

void LevelCompleteOverlaySystem::render_tally_table( const TallyCounts &counts, const std::optional<TallyPulse> &pulse )
{
  const auto &table = m_layout->m_tables.at( m_tally_table_idx );
  ImGui::SetCursorScreenPos( ImVec2( table.rect.position.x, table.rect.position.y ) );
  ImGui::PushID( table.name.c_str() );
  // the layout's font size is already UI-scaled
  Sys::ScopedImGuiFont table_font( "font.default", Cmp::FontStyle::REGULAR, static_cast<float>( table.font_size ) );
  ImGui::PushStyleColor( ImGuiCol_Text, ImVec4( 1.f, 1.f, 1.f, 1.f ) );
  // the row being counted, tinted from white toward the pulse colour
  std::optional<ImVec4> pulse_colour;
  if ( pulse )
  {
    const float strength = std::clamp( pulse->strength, 0.f, 1.f );
    const auto tint = [strength]( std::uint8_t channel ) { return 1.f + ( ( ( static_cast<float>( channel ) / 255.f ) - 1.f ) * strength ); };
    pulse_colour = ImVec4( tint( pulse->colour.r ), tint( pulse->colour.g ), tint( pulse->colour.b ), 1.f );
  }
  if ( begin_caption_value_table( "##tally", kTallyColumnPadding * m_layout->scale() ) )
  {
    for ( const auto &[key, caption] : table.rows )
    {
      ImGui::TableNextRow();
      // the whole row (caption and value) flashes while its entry is counted
      const bool pulsing = pulse_colour and key == pulse->row;
      if ( pulsing ) { ImGui::PushStyleColor( ImGuiCol_Text, *pulse_colour ); }
      ImGui::TableSetColumnIndex( 0 );
      ImGui::TextUnformatted( caption.c_str() );
      ImGui::TableSetColumnIndex( 1 );
      // row keys are checked in the constructor
      ImGui::TextUnformatted( std::to_string( tally_value( counts, key ).value_or( 0 ) ).c_str() );
      if ( pulsing ) { ImGui::PopStyleColor(); }
    }
    ImGui::EndTable();
  }
  ImGui::PopStyleColor();
  ImGui::PopID();
}

void LevelCompleteOverlaySystem::render_table_item( const Icon &item, sf::Color highlight )
{
  const auto &icon = m_layout->m_icons.at( m_table_item_idx );
  const sf::Vector2f unscaled = sprite_size( item.sprite, 1.f );
  if ( unscaled.x <= 0.f or unscaled.y <= 0.f ) { return; }

  // fit the sprite inside the rect, centred
  const float fit = std::min( icon.rect.size.x / unscaled.x, icon.rect.size.y / unscaled.y );
  const sf::Vector2f size = unscaled * fit;
  const sf::Vector2f pos = icon.rect.getCenter() - ( size / 2.f );
  render_icon( item.sprite, item.sprite_index, pos, fit );
  highlight_rect( sf::FloatRect( pos, size ), m_layout->scale(), highlight );
}

std::optional<int> LevelCompleteOverlaySystem::tally_value( const TallyCounts &counts, std::string_view key )
{
  if ( key == kPartsRow ) { return counts.barrel_parts; }
  if ( key == kFullBarrelsRow ) { return counts.full_barrels; }
  if ( key == kJarsRow ) { return counts.inventory_jars; }
  if ( key == kSparePartsRow ) { return counts.inventory_parts; }
  return std::nullopt;
}

void LevelCompleteOverlaySystem::render_icon_rows( std::span<const IconRow> icon_rows, sf::Vector2f top_left, float scale )
{
  const float icon_scale = kInventoryIconScale * scale;
  const float row_gap = kRowGap * scale;
  const sf::Vector2f padding = panel_padding( scale );

  // measure every non-empty row first, to size the panel round them
  struct RowSize
  {
    float width{ 0.f };
    float height{ 0.f };
    float gap{ 0.f };
  };
  std::vector<RowSize> row_sizes( icon_rows.size() );
  sf::Vector2f content_size{ 0.f, 0.f };
  for ( std::size_t row_idx = 0; row_idx < icon_rows.size(); ++row_idx )
  {
    const IconRow &row = icon_rows[row_idx];
    if ( row.icons.empty() ) { continue; }
    RowSize &row_size = row_sizes.at( row_idx );
    for ( const Icon &icon : row.icons )
    {
      const sf::Vector2f size = sprite_size( icon.sprite, icon_scale );
      row_size.gap = std::max( row_size.gap, size.x * kIconGapFraction );
      row_size.width += size.x;
      row_size.height = std::max( row_size.height, size.y );
    }
    row_size.width += static_cast<float>( row.icons.size() - 1 ) * row_size.gap;
    content_size.x = std::max( content_size.x, row_size.width );
    content_size.y += row_size.height + ( content_size.y > 0.f ? row_gap : 0.f );
  }

  draw_panel( sf::FloatRect( top_left, content_size + ( 2.f * padding ) ), scale );

  float row_top = top_left.y + padding.y;
  for ( std::size_t row_idx = 0; row_idx < icon_rows.size(); ++row_idx )
  {
    const IconRow &row = icon_rows[row_idx];
    if ( row.icons.empty() ) { continue; }
    const RowSize &row_size = row_sizes.at( row_idx );

    float icon_x = top_left.x + padding.x;
    for ( std::size_t icon_idx = 0; icon_idx < row.icons.size(); ++icon_idx )
    {
      const Icon &icon = row.icons[icon_idx];
      const sf::Vector2f size = sprite_size( icon.sprite, icon_scale );
      // vertically centred in the row
      const sf::Vector2f icon_pos( icon_x, row_top + ( ( row_size.height - size.y ) / 2.f ) );
      render_icon( icon.sprite, icon.sprite_index, icon_pos, icon_scale );
      if ( row.progress )
      {
        const sf::FloatRect rect( icon_pos, size );
        if ( icon_idx < row.progress->current ) { dim_rect( rect ); }
        else if ( icon_idx == row.progress->current ) { highlight_rect( rect, scale, row.highlight ); }
      }
      icon_x += size.x + row_size.gap;
    }
    row_top += row_size.height + row_gap;
  }
}

void LevelCompleteOverlaySystem::render_empty_slots( std::size_t slot_count, sf::Vector2f top_left, float scale )
{
  if ( slot_count == 0 ) { return; }
  // the same cell size and spacing as an icon in render_icon_rows()
  const sf::Vector2f slot_size = Constants::kGridSizePxF * kInventoryIconScale * scale;
  const float gap = slot_size.x * kIconGapFraction;
  const sf::Vector2f padding = panel_padding( scale );
  const sf::Vector2f content_size( ( static_cast<float>( slot_count ) * slot_size.x ) + ( static_cast<float>( slot_count - 1 ) * gap ), slot_size.y );
  draw_panel( sf::FloatRect( top_left, content_size + ( 2.f * padding ) ), scale );

  // styled like a barrel slot's empty part outlines
  const auto &style = empty_slot_style();
  const ImU32 fill = IM_COL32( style.fill_color.r, style.fill_color.g, style.fill_color.b, style.fill_color.a );
  const ImU32 line = IM_COL32( style.line_color.r, style.line_color.g, style.line_color.b, style.line_color.a );
  ImDrawList *draw_list = ImGui::GetWindowDrawList();
  sf::Vector2f slot_pos = top_left + padding;
  for ( std::size_t idx = 0; idx < slot_count; ++idx )
  {
    const ImVec2 slot_min( slot_pos.x, slot_pos.y );
    const ImVec2 slot_max( slot_pos.x + slot_size.x, slot_pos.y + slot_size.y );
    draw_list->AddRectFilled( slot_min, slot_max, fill );
    draw_list->AddRect( slot_min, slot_max, line, 0.f, 0, kLineWidth * scale );
    slot_pos.x += slot_size.x + gap;
  }
}

float LevelCompleteOverlaySystem::render_caption( std::string_view caption, sf::Vector2f top_left, float scale )
{
  const float font_size = kCaptionFontSize * scale;
  draw_text( caption, font_size, top_left, sf::Color::White, TextAlign::LEFT, sf::Color::Black, kTextOutline * scale );
  return measure_text( caption, font_size ).y + ( kCaptionGap * scale );
}

} // namespace Game::Sys
