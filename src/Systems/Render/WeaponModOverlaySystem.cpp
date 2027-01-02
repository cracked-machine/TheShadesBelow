#include <Components/AnimData.hpp>
#include <Components/Inventory/InventoryDrag.hpp>
#include <Components/Inventory/WorldItem.hpp>
#include <Components/Player/WeaponModDrag.hpp>
#include <Components/Player/WeaponModSlot.hpp>
#include <Components/Player/WeaponMods.hpp>
#include <Components/SceneSettings/Paused.hpp>
#include <Systems/Render/WeaponModOverlaySystem.hpp>
#include <Systems/Stores/FontStore.hpp>
#include <Systems/Stores/ItemStore.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Player.hpp>

#include <SFML/Graphics/Color.hpp>
#include <SFML/Window/Mouse.hpp>

#include <imgui.h>
#include <imgui_internal.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <string>

namespace Game::Sys
{

namespace
{

using WeaponMods = Cmp::Player::WeaponMods;
using WeaponModSlot = Cmp::Player::WeaponModSlot;

//! @brief Find a layout outline by name.
//! @return The outline, or nullptr if the layout has none by that name.
const Render::UiLayout::Outline *find_outline( const Render::UiLayout &ui_layout, std::string_view name )
{
  const auto it = std::ranges::find( ui_layout.m_outlines, name, &Render::UiLayout::Outline::name );
  return it == ui_layout.m_outlines.end() ? nullptr : &*it;
}

} // namespace

WeaponModOverlaySystem::WeaponModOverlaySystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseOverlaySystem( reg, window, sound_bank ),
      m_ui_layout( std::make_unique<Render::UiLayout>( "res/ui/weaponmod.json" ) )
{
  // a socket missing from the layout can never take a mod
  for ( const auto &part_info : WeaponModSlot::kParts )
  {
    if ( not find_outline( *m_ui_layout, part_info.outline_name ) )
    {
      SPDLOG_ERROR( "No '{}' ui_outline in res/ui/weaponmod.json: mods can't be installed there", part_info.outline_name );
    }
  }
}

bool WeaponModOverlaySystem::is_open() { return get_pause_reason( reg() ) == Cmp::SceneSettings::Paused::Reason::WEAPON_MOD; }

void WeaponModOverlaySystem::open()
{
  // refused while paused for any reason, e.g. a pausing tooltip: it never opens on top of another modal overlay
  if ( get_pause_reason( reg() ) != Cmp::SceneSettings::Paused::Reason::NONE ) { return; }
  set_pause_reason( Cmp::SceneSettings::Paused::Reason::WEAPON_MOD );
  on_modal_open();
}

void WeaponModOverlaySystem::close()
{
  if ( not is_open() ) { return; }
  set_pause_reason( Cmp::SceneSettings::Paused::Reason::NONE );
  // no sockets to drop on or drag from while closed
  for ( auto [player_entt, mods_cmp] : reg().view<WeaponMods>().each() )
  {
    mods_cmp.m_panel_rect.reset();
  }
  for ( auto [slot_entt, slot_cmp] : reg().view<WeaponModSlot>().each() )
  {
    slot_cmp.m_screen_rect.reset();
  }
  reg().clear<Cmp::Player::WeaponModDrag>();
  on_modal_close();
}

void WeaponModOverlaySystem::update( [[maybe_unused]] sf::Time dt )
{
  if ( not is_open() ) { return; }
  auto mods_view = reg().view<WeaponMods>();
  if ( mods_view.empty() ) { return; }
  auto &mods_cmp = mods_view.get<WeaponMods>( mods_view.front() );

  // the layout is authored at its Tiled map size; rescale it if the window resolution has changed (no-op otherwise)
  m_ui_layout->sync_to( m_window.getSize() );
  update_hit_rects( mods_cmp );

  // all ImGui, so the overlay draws in front of other ImGui overlays (e.g. the HUD's meters). SFML would draw under them
  ImGui::PushFont( Sys::FontStore::get_imgui_font( "font.default", Cmp::FontStyle::REGULAR, Sys::FontStore::kImGuiDefaultPx ) );
  if ( begin_layout_window( *m_ui_layout, "##weapon_mod", ImGuiWindowFlags_None ) )
  {
    render_outlines_imgui( *m_ui_layout );
    for ( const auto &icon : m_ui_layout->m_icons )
    {
      render_icon( icon.type, static_cast<std::size_t>( icon.index ), icon.rect.position, icon.scale );
    }
    render_installed_mods();
    // Tiled point y is the text baseline; the text's top is about a font size above it
    for ( const auto &text : m_ui_layout->m_texts )
    {
      const auto font_size = static_cast<float>( text.font_size );
      draw_text( text.value, font_size, text.rect.position - sf::Vector2f{ 0.f, font_size }, sf::Color::Black );
    }
  }
  ImGui::End();
  render_drag_icon();
  ImGui::PopFont();
}

void WeaponModOverlaySystem::update_hit_rects( WeaponMods &mods_cmp )
{
  // the panel is the first main_outline, as begin_layout_window() places the overlay's window over it
  const auto *panel = find_outline( *m_ui_layout, "main_outline" );
  mods_cmp.m_panel_rect = panel ? std::optional( panel->rect ) : std::nullopt;
  for ( auto [slot_entt, slot_cmp] : reg().view<WeaponModSlot>().each() )
  {
    const auto *socket = find_outline( *m_ui_layout, WeaponModSlot::info( slot_cmp.m_part ).outline_name );
    slot_cmp.m_screen_rect = socket ? std::optional( socket->rect ) : std::nullopt;
  }
}

void WeaponModOverlaySystem::render_installed_mods()
{
  // a mod being dragged out of its socket is drawn under the cursor instead
  const auto drag_view = reg().view<Cmp::Player::WeaponModDrag>();
  const std::optional<WeaponModSlot::Part> dragged_part =
      drag_view.empty() ? std::nullopt : std::optional( drag_view.get<Cmp::Player::WeaponModDrag>( drag_view.front() ).m_from_part );

  for ( auto [slot_entt, slot_cmp] : reg().view<WeaponModSlot>().each() )
  {
    if ( slot_cmp.empty() or dragged_part == slot_cmp.m_part ) continue;
    const auto icon_it = std::ranges::find( m_ui_layout->m_icons, WeaponModSlot::info( slot_cmp.m_part ).icon_name, &Render::UiLayout::Icon::name );
    if ( icon_it == m_ui_layout->m_icons.end() ) continue;
    const auto &item = Sys::ItemStore::instance().get( slot_cmp.m_mod );
    render_icon( item.sprite_type, item.icon_sprite_index(), icon_it->rect.position, icon_it->scale );
  }
}

void WeaponModOverlaySystem::render_drag_icon()
{
  // a release missed while a menu was open leaves a drag until the next press; never draw it then
  if ( not sf::Mouse::isButtonPressed( sf::Mouse::Button::Left ) ) return;

  // the dragged item: an inventory slot's (with the frame it already has), or an installed mod
  Sys::SpriteKey sprite_type;
  std::size_t sprite_index = 0;
  if ( const auto inv_drag_view = reg().view<Cmp::InventoryDrag>(); not inv_drag_view.empty() )
  {
    const auto from_slot = inv_drag_view.get<Cmp::InventoryDrag>( inv_drag_view.front() ).m_from_slot;
    const auto slot_entt = Utils::Player::get_inventory_slot_entt( reg(), from_slot );
    const auto *anim_cmp = slot_entt == entt::null ? nullptr : reg().try_get<Cmp::AnimData>( slot_entt );
    if ( not anim_cmp ) return;
    sprite_type = anim_cmp->m_sprite_type;
    sprite_index = anim_cmp->getFrameIndexOffset();
  }
  else if ( const auto mod_drag_view = reg().view<Cmp::Player::WeaponModDrag>(); not mod_drag_view.empty() )
  {
    const auto from_part = mod_drag_view.get<Cmp::Player::WeaponModDrag>( mod_drag_view.front() ).m_from_part;
    const Cmp::WorldItem *item = nullptr;
    for ( auto [slot_entt, slot_cmp] : reg().view<WeaponModSlot>().each() )
    {
      if ( slot_cmp.m_part == from_part and not slot_cmp.empty() ) item = &Sys::ItemStore::instance().get( slot_cmp.m_mod );
    }
    if ( not item ) return;
    sprite_type = item->sprite_type;
    sprite_index = item->icon_sprite_index();
  }
  else { return; }

  // at the sockets' icon size, so it previews how it will look installed
  const auto icon_it = std::ranges::find( m_ui_layout->m_icons, WeaponModSlot::kParts.front().icon_name, &Render::UiLayout::Icon::name );
  const float scale = icon_it == m_ui_layout->m_icons.end() ? ui_scale( m_ui_layout.get() ) : icon_it->scale;

  // the dragged item follows the cursor, centred on it, faded so the socket or slot under it shows. Its own window,
  // brought to the front, so it draws over the overlay's panel and outside it (e.g. over the HUD inventory)
  static constexpr uint8_t kDragIconAlpha = 160;
  const sf::Vector2f sprite_size = Sys::SpriteStore::instance().get( sprite_type ).sprite_size() * scale;
  const sf::Vector2f mouse_pos( sf::Mouse::getPosition( m_window ) );
  const sf::Vector2f icon_pos = mouse_pos - ( sprite_size / 2.f );
  constexpr ImGuiWindowFlags kDragWindowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings |
                                                ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoMove;
  ImGui::SetNextWindowPos( ImVec2( icon_pos.x, icon_pos.y ) );
  ImGui::SetNextWindowSize( ImVec2( sprite_size.x, sprite_size.y ) );
  ImGui::PushStyleVar( ImGuiStyleVar_WindowPadding, ImVec2( 0.f, 0.f ) );
  ImGui::PushStyleVar( ImGuiStyleVar_WindowBorderSize, 0.f );
  if ( ImGui::Begin( "##weapon_mod_drag", nullptr, kDragWindowFlags ) )
  {
    ImGui::BringWindowToDisplayFront( ImGui::GetCurrentWindow() );
    render_icon( sprite_type, sprite_index, icon_pos, scale, sf::Color( 255, 255, 255, kDragIconAlpha ) );
  }
  ImGui::End();
  ImGui::PopStyleVar( 2 );
}

} // namespace Game::Sys
