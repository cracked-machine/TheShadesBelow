#include <Audio/SoundBank.hpp>
#include <Components/Persistent/DisplayResolution.hpp>
#include <Components/Persistent/ResetTutorial.hpp>
#include <Components/Persistent/TooltipsSeen.hpp>
#include <Components/Player/Character.hpp>
#include <Components/Position.hpp>
#include <Components/SceneSettings/CurrentScene.hpp>
#include <Components/SceneSettings/Paused.hpp>
#include <Events/AddInventoryEvent.hpp>
#include <Events/AltarApproachedEvent.hpp>
#include <Events/AltarBloodOfferedEvent.hpp>
#include <Events/BloodRefusedEvent.hpp>
#include <Events/ConsumeRefusedEvent.hpp>
#include <Events/DismissTooltipEvent.hpp>
#include <Events/GrimoireDiscoveryEvent.hpp>
#include <Events/ItemPickedUpEvent.hpp>
#include <Events/LeaveRefusedEvent.hpp>
#include <Events/DrKnoxConfrontedEvent.hpp>
#include <Events/DrKnoxFleeEvent.hpp>
#include <Events/HorseFoundEvent.hpp>
#include <Events/TooltipClosedEvent.hpp>
#include <Events/UniversityDoorLockedEvent.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/TooltipOverlaySystem.hpp>
#include <Systems/Stores/ItemStore.hpp>
#include <Systems/Stores/NpcStore.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Utils.hpp>

#include <imgui.h>

#include <algorithm>
#include <array>
#include <fstream>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <string_view>
#include <utility>

namespace Game::Sys
{

namespace
{

//! @brief Whether a tooltip's item condition matches the event's item. A condition ending in '*' matches any item key
//! with that prefix (e.g. "item.grave.blood*"), otherwise the keys must be equal. An empty condition matches any item.
bool item_condition_matches( std::string_view condition, std::string_view item )
{
  if ( condition.empty() ) return true;
  if ( condition.ends_with( '*' ) ) return item.starts_with( condition.substr( 0, condition.size() - 1 ) );
  return condition == item;
}

//! @brief Read an sf::Color from a json object with r, g, b and (optional) a fields.
sf::Color get_colour( const nlohmann::json &json_data, const sf::Color &fallback )
{
  if ( not json_data.is_object() ) { return fallback; }
  return { json_data.value( "r", fallback.r ), json_data.value( "g", fallback.g ), json_data.value( "b", fallback.b ),
           json_data.value( "a", fallback.a ) };
}

//! @brief Get the scene named by a tooltip's "scenes" entry, e.g. "village", or std::nullopt for an unknown name.
std::optional<Cmp::SceneSettings::SceneId> parse_scene_id( std::string_view name )
{
  using Cmp::SceneSettings::SceneId;
  static constexpr std::array<std::pair<std::string_view, SceneId>, 12> kSceneNames{ {
      { "graveyard", SceneId::GRAVEYARD },
      { "shop", SceneId::SHOP },
      { "barber_surgeon", SceneId::BARBER_SURGEON },
      { "ruin_upper_floor", SceneId::RUIN_UPPER_FLOOR },
      { "ruin_lower_floor", SceneId::RUIN_LOWER_FLOOR },
      { "crypt", SceneId::CRYPT },
      { "title", SceneId::TITLE },
      { "settings_menu", SceneId::SETTINGS_MENU },
      { "game_over", SceneId::GAME_OVER },
      { "level_complete", SceneId::LEVEL_COMPLETE },
      { "village", SceneId::VILLAGE },
      { "university", SceneId::UNIVERSITY },
  } };
  const auto it = std::ranges::find( kSceneNames, name, &std::pair<std::string_view, SceneId>::first );
  if ( it == kSceneNames.end() ) return std::nullopt;
  return it->second;
}

} // namespace

TooltipOverlaySystem::TooltipOverlaySystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseOverlaySystem( reg, window, sound_bank )
{
  load_definitions( "res/json/tooltips.json" );
  std::ignore = get_systems_event_queue().sink<Events::AddInventoryEvent>().connect<&TooltipOverlaySystem::on_add_inventory_event>( this );
  std::ignore = get_systems_event_queue().sink<Events::ItemPickedUpEvent>().connect<&TooltipOverlaySystem::on_item_picked_up_event>( this );
  std::ignore = get_systems_event_queue().sink<Events::GrimoireDiscoveryEvent>().connect<&TooltipOverlaySystem::on_grimoire_discovery_event>( this );
  std::ignore = get_systems_event_queue().sink<Events::BloodRefusedEvent>().connect<&TooltipOverlaySystem::on_blood_refused_event>( this );
  std::ignore = get_systems_event_queue().sink<Events::LeaveRefusedEvent>().connect<&TooltipOverlaySystem::on_leave_refused_event>( this );
  std::ignore = get_systems_event_queue().sink<Events::DrKnoxFleeEvent>().connect<&TooltipOverlaySystem::on_drknox_flee_event>( this );
  std::ignore = get_systems_event_queue().sink<Events::DrKnoxConfrontedEvent>().connect<&TooltipOverlaySystem::on_drknox_confronted_event>( this );
  std::ignore = get_systems_event_queue().sink<Events::HorseFoundEvent>().connect<&TooltipOverlaySystem::on_horse_found_event>( this );
  std::ignore = get_systems_event_queue().sink<Events::UniversityDoorLockedEvent>().connect<&TooltipOverlaySystem::on_university_door_locked_event>( this );
  std::ignore = get_systems_event_queue().sink<Events::AltarApproachedEvent>().connect<&TooltipOverlaySystem::on_altar_approached_event>( this );
  std::ignore = get_systems_event_queue().sink<Events::AltarBloodOfferedEvent>().connect<&TooltipOverlaySystem::on_altar_blood_offered_event>( this );
  std::ignore = get_systems_event_queue().sink<Events::ConsumeRefusedEvent>().connect<&TooltipOverlaySystem::on_consume_refused_event>( this );
  std::ignore = get_systems_event_queue().sink<Events::DismissTooltipEvent>().connect<&TooltipOverlaySystem::on_dismiss_tooltip_event>( this );
  SPDLOG_DEBUG( "TooltipOverlaySystem initialized with {} tooltips", m_definitions.size() );
}

void TooltipOverlaySystem::load_definitions( const std::string &path )
{
  std::ifstream input_file( path );
  if ( not input_file.is_open() )
  {
    SPDLOG_ERROR( "Failed to open {}, tooltips are disabled", path );
    m_enabled = false;
    return;
  }

  nlohmann::json json_data = nlohmann::json::parse( input_file, nullptr, false );
  if ( json_data.is_discarded() or not json_data.is_object() )
  {
    SPDLOG_ERROR( "Failed to parse {}, tooltips are disabled", path );
    m_enabled = false;
    return;
  }

  m_enabled = json_data.value( "enabled", true );

  if ( json_data.contains( "panel" ) and json_data["panel"].is_object() )
  {
    const auto &panel = json_data["panel"];
    m_style.font_size = panel.value( "font_size", m_style.font_size );
    m_style.padding = panel.value( "padding", m_style.padding );
    if ( panel.contains( "fill_colour" ) ) { m_style.fill_colour = get_colour( panel["fill_colour"], m_style.fill_colour ); }
    if ( panel.contains( "line_colour" ) ) { m_style.line_colour = get_colour( panel["line_colour"], m_style.line_colour ); }
    if ( panel.contains( "text_colour" ) ) { m_style.text_colour = get_colour( panel["text_colour"], m_style.text_colour ); }
  }

  if ( not json_data.contains( "tooltips" ) or not json_data["tooltips"].is_array() ) { return; }
  for ( const auto &entry : json_data["tooltips"] )
  {
    if ( not entry.is_object() or not entry.contains( "id" ) or not entry.contains( "trigger" ) or not entry.contains( "text" ) )
    {
      SPDLOG_WARN( "Skipping tooltip in {}: 'id', 'trigger' and 'text' are required", path );
      continue;
    }

    TooltipDef def;
    def.id = entry.value( "id", "" );
    def.trigger = entry.value( "trigger", "" );
    def.text = entry.value( "text", "" );
    def.pause = entry.value( "pause", false );
    if ( entry.contains( "scenes" ) )
    {
      bool scenes_valid = true;
      for ( const auto &scene_json : entry["scenes"] )
      {
        const auto scene_id = parse_scene_id( scene_json.get<std::string>() );
        if ( not scene_id )
        {
          SPDLOG_WARN( "Skipping tooltip '{}' in {}: unknown scene '{}'", def.id, path, scene_json.get<std::string>() );
          scenes_valid = false;
          break;
        }
        def.scenes.push_back( *scene_id );
      }
      if ( not scenes_valid ) { continue; }
    }
    // a pausing tooltip without a duration waits for Enter; otherwise it times out (by default after 5 seconds)
    if ( entry.contains( "duration_s" ) ) { def.duration = sf::seconds( entry.value( "duration_s", 0.f ) ); }
    else if ( def.pause ) { def.duration = std::nullopt; }
    if ( entry.contains( "condition" ) and entry["condition"].is_object() ) { def.item = entry["condition"].value( "item", "" ); }
    const auto position = parse_position( entry );
    if ( not position )
    {
      SPDLOG_WARN( "Skipping tooltip '{}': 'position' must be {{\"x\", \"y\"}}, \"above_source\" or \"above_player\"", def.id );
      continue;
    }
    def.position = *position;

    const std::string frequency = entry.value( "frequency", "once" );
    if ( frequency == "once" ) { def.frequency = Frequency::ONCE; }
    else if ( frequency == "always" ) { def.frequency = Frequency::ALWAYS; }
    else if ( frequency == "disabled" ) { def.frequency = Frequency::DISABLED; }
    else
    {
      SPDLOG_WARN( "Skipping tooltip '{}': unknown frequency '{}'", def.id, frequency );
      continue;
    }

    m_definitions.push_back( std::move( def ) );
  }
}

std::optional<TooltipOverlaySystem::TooltipPosition> TooltipOverlaySystem::parse_position( const nlohmann::json &entry )
{
  TooltipPosition position;
  if ( not entry.contains( "position" ) ) { return position; }
  const auto &json_position = entry["position"];
  if ( json_position.is_string() )
  {
    const auto anchor = json_position.get<std::string>();
    if ( anchor == "above_source" ) { position.anchor = TooltipPosition::Anchor::SOURCE; }
    else if ( anchor == "above_player" ) { position.anchor = TooltipPosition::Anchor::PLAYER; }
    else { return std::nullopt; }
    return position;
  }
  if ( json_position.is_object() )
  {
    position.screen = { json_position.value( "x", position.screen.x ), json_position.value( "y", position.screen.y ) };
    return position;
  }
  return std::nullopt;
}

void TooltipOverlaySystem::on_add_inventory_event( const Events::AddInventoryEvent &event )
{
  if ( not m_enabled ) { return; }
  m_candidates.push_back( { "AddInventoryEvent", event.m_item.str() } );
}

void TooltipOverlaySystem::on_item_picked_up_event( const Events::ItemPickedUpEvent &event )
{
  if ( not m_enabled ) { return; }
  m_candidates.push_back( { "ItemPickedUpEvent", event.m_item.str() } );
}

void TooltipOverlaySystem::on_grimoire_discovery_event( const Events::GrimoireDiscoveryEvent &event )
{
  if ( not m_enabled ) { return; }
  m_candidates.push_back( { "GrimoireDiscoveryEvent", event.m_key } );
}

void TooltipOverlaySystem::on_leave_refused_event( const Events::LeaveRefusedEvent &event )
{
  if ( not m_enabled ) { return; }
  m_candidates.push_back( { "LeaveRefusedEvent", "", event.horse_bounds } );
}

void TooltipOverlaySystem::on_drknox_flee_event( const Events::DrKnoxFleeEvent &event )
{
  if ( not m_enabled ) { return; }
  m_candidates.push_back( { "DrKnoxFleeEvent", "", event.knox_bounds } );
}

void TooltipOverlaySystem::on_drknox_confronted_event( const Events::DrKnoxConfrontedEvent &event )
{
  if ( not m_enabled ) { return; }
  m_candidates.push_back( { "DrKnoxConfrontedEvent", "", event.knox_bounds } );
}

void TooltipOverlaySystem::on_horse_found_event( const Events::HorseFoundEvent &event )
{
  if ( not m_enabled ) { return; }
  m_candidates.push_back( { "HorseFoundEvent", "", event.horse_bounds } );
}

void TooltipOverlaySystem::on_university_door_locked_event( const Events::UniversityDoorLockedEvent &event )
{
  if ( not m_enabled ) { return; }
  m_candidates.push_back( { "UniversityDoorLockedEvent", "", event.door_bounds } );
}

void TooltipOverlaySystem::on_blood_refused_event( const Events::BloodRefusedEvent &event )
{
  if ( not m_enabled ) { return; }
  m_candidates.push_back( { "BloodRefusedEvent", "", event.altar_bounds } );
}

void TooltipOverlaySystem::on_altar_approached_event( const Events::AltarApproachedEvent &event )
{
  if ( not m_enabled ) { return; }
  m_candidates.push_back( { "AltarApproachedEvent", "", event.altar_bounds } );
}

void TooltipOverlaySystem::on_altar_blood_offered_event( const Events::AltarBloodOfferedEvent &event )
{
  if ( not m_enabled ) { return; }
  m_candidates.push_back( { "AltarBloodOfferedEvent", "", event.altar_bounds } );
}

void TooltipOverlaySystem::on_consume_refused_event( const Events::ConsumeRefusedEvent &event )
{
  if ( not m_enabled ) { return; }
  m_candidates.push_back( { "ConsumeRefusedEvent", event.m_item.str() } );
}

void TooltipOverlaySystem::update( sf::Time dt )
{
  check_reset();

  if ( m_enabled and not m_candidates.empty() )
  {
    sync_seen();
    bool seen_changed = false;
    for ( const auto &candidate : m_candidates )
    {
      const auto *def = find_match( candidate );
      if ( not def ) { continue; }

      activate( { def->id, format_text( *def, candidate ), def->duration, def->frequency, def->position, candidate.source_bounds, def->pause } );
      if ( def->frequency == Frequency::ONCE )
      {
        m_seen.insert( def->id );
        PersistSystem::get<Cmp::Persist::TooltipsSeen>( reg() ).insert( def->id );
        seen_changed = true;
      }
    }
    if ( seen_changed ) { PersistSystem::save_component<Cmp::Persist::TooltipsSeen>( reg() ); }
  }
  m_candidates.clear();

  if ( m_active and m_active->remaining )
  {
    *m_active->remaining -= dt;
    if ( *m_active->remaining <= sf::Time::Zero ) { close_active(); }
  }

  sync_pause_setting();
  render();
}

std::optional<sf::Time> TooltipOverlaySystem::get_duration( const std::string &id ) const
{
  const auto def = std::ranges::find( m_definitions, id, &TooltipDef::id );
  if ( def == m_definitions.end() ) return std::nullopt;
  return def->duration;
}

void TooltipOverlaySystem::cancel_all()
{
  m_active.reset();
  m_candidates.clear();
}

void TooltipOverlaySystem::activate( ActiveTooltip tooltip )
{
  // a repeating notification must not hide a one-time tutorial; otherwise the newest tooltip replaces the active one
  if ( tooltip.frequency == Frequency::ALWAYS and m_active and m_active->frequency == Frequency::ONCE ) { return; }
  m_active = std::move( tooltip );
}

void TooltipOverlaySystem::close_active()
{
  if ( not m_active ) { return; }
  const std::string id = m_active->id;
  m_active.reset();
  // after the reset: a handler may raise another tooltip, or change scene
  get_systems_event_queue().trigger( Events::TooltipClosedEvent{ id } );
}

void TooltipOverlaySystem::on_dismiss_tooltip_event( [[maybe_unused]] const Events::DismissTooltipEvent &event )
{
  close_active();
  // resume now, so gameplay doesn't stay paused until the next update()
  sync_pause_setting();
}

void TooltipOverlaySystem::sync_pause_setting()
{
  using Reason = Cmp::SceneSettings::Paused::Reason;
  const Reason reason = get_pause_reason( reg() );
  const bool want_pause = m_active and m_active->pause;
  // only ever NONE <-> TOOLTIP: a tooltip pause never starts while the pause menu is open, nor closes it
  if ( want_pause and reason == Reason::NONE )
  {
    set_pause_reason( Reason::TOOLTIP );
    // sound effects keep playing in the background, but looping ones must not play on for the whole pause
    cancel_bow_draw();
    m_sound_bank.suspend_effect_loops();
  }
  else if ( not want_pause and reason == Reason::TOOLTIP )
  {
    set_pause_reason( Reason::NONE );
    m_sound_bank.resume_effect_loops();
  }
}

void TooltipOverlaySystem::check_reset()
{
  auto &reset = PersistSystem::get<Cmp::Persist::ResetTutorial>( reg() );
  if ( not reset.get_value() ) { return; }

  SPDLOG_INFO( "Resetting tutorial tooltips" );
  // m_seen must be cleared too, otherwise sync_seen() would merge the old ids straight back
  m_seen.clear();
  m_active.reset();
  PersistSystem::get<Cmp::Persist::TooltipsSeen>( reg() ).get_value().clear();
  reset.get_value() = false;
  PersistSystem::save_component<Cmp::Persist::TooltipsSeen>( reg() );
  PersistSystem::save_component<Cmp::Persist::ResetTutorial>( reg() );
}

void TooltipOverlaySystem::sync_seen()
{
  auto &scene_seen = PersistSystem::get<Cmp::Persist::TooltipsSeen>( reg() ).get_value();
  m_seen.insert( scene_seen.begin(), scene_seen.end() );
  scene_seen = m_seen;
}

const TooltipOverlaySystem::TooltipDef *TooltipOverlaySystem::find_match( const Candidate &candidate )
{
  for ( const auto &def : m_definitions )
  {
    if ( def.trigger != candidate.trigger ) { continue; }
    if ( not item_condition_matches( def.item, candidate.item ) ) { continue; }
    if ( def.frequency == Frequency::DISABLED ) { continue; }
    if ( def.frequency == Frequency::ONCE and m_seen.contains( def.id ) ) { continue; }
    // not used in this scene: a one-time tooltip stays unseen, for a scene it is used in
    if ( not def.scenes.empty() and
         std::ranges::none_of( def.scenes, [this]( Cmp::SceneSettings::SceneId scene_id ) { return Utils::is_current_scene( reg(), scene_id ); } ) )
    {
      continue;
    }
    return &def;
  }
  return nullptr;
}

std::string TooltipOverlaySystem::format_text( const TooltipDef &def, const Candidate &candidate )
{
  static constexpr std::string_view kItemPlaceholder = "{item}";
  static constexpr std::string_view kDismissHint = "\nPress <Enter> to dismiss.";
  std::string text = def.text;
  // only Enter hides a tooltip without a duration, so tell the player
  if ( not def.duration ) { text += kDismissHint; }
  const auto pos = text.find( kItemPlaceholder );
  if ( pos == std::string::npos or candidate.item.empty() ) { return text; }

  // the candidate is an item or, for grimoire NPC pages, an NPC
  const Sys::SpriteKey sprite_key = candidate.item.starts_with( "npc." )
                                        ? Sys::NpcStore::instance().get( Sys::NpcKey( candidate.item ) ).sprite_type_list.front()
                                        : Sys::ItemStore::instance().get( Sys::ItemKey( candidate.item ) ).sprite_type;
  text.replace( pos, kItemPlaceholder.size(), Sys::SpriteStore::instance().get( sprite_key ).display_name() );
  return text;
}

sf::Vector2f TooltipOverlaySystem::panel_centre( sf::Vector2f panel_size, sf::Vector2f display_size ) const
{
  const TooltipPosition &position = m_active->position;

  // the world bounds to sit above, if the anchor has any
  std::optional<sf::FloatRect> anchor_bounds;
  if ( position.anchor == TooltipPosition::Anchor::SOURCE ) { anchor_bounds = m_active->source_bounds; }
  else if ( position.anchor == TooltipPosition::Anchor::PLAYER )
  {
    for ( auto [entity, player_cmp, player_pos] : reg().view<const Cmp::Player::Character, const Cmp::Position>().each() )
    {
      anchor_bounds = player_pos;
      break;
    }
  }
  if ( not anchor_bounds ) { return { display_size.x * position.screen.x, display_size.y * position.screen.y }; }

  // centred above the anchor's top edge, recomputed every frame so the panel follows the camera
  constexpr float kSourceGapPx = 8.f;
  const sf::FloatRect &bounds = *anchor_bounds;
  const sf::Vector2f top_centre = world_to_screen( { bounds.position.x + ( bounds.size.x * 0.5f ), bounds.position.y } );
  sf::Vector2f centre{ top_centre.x, top_centre.y - kSourceGapPx - ( panel_size.y * 0.5f ) };
  // keep the whole panel on screen, e.g. when the source is near the view edge
  const sf::Vector2f half = panel_size * 0.5f;
  centre.x = std::clamp( centre.x, half.x, std::max( half.x, display_size.x - half.x ) );
  centre.y = std::clamp( centre.y, half.y, std::max( half.y, display_size.y - half.y ) );
  return centre;
}

void TooltipOverlaySystem::render()
{
  if ( not m_active ) { return; }

  const sf::Vector2u display_resolution = PersistSystem::get<Cmp::Persist::DisplayResolution>( reg() );
  const sf::Vector2f display_size( display_resolution );

  // all ImGui, panel included: ImGui renders after every SFML draw, so the tooltip stays over the HUD's ImGui widgets
  const auto font_size = static_cast<float>( m_style.font_size );
  const sf::Vector2f text_size = measure_text( m_active->text, font_size );
  const sf::Vector2f panel_size = text_size + sf::Vector2f{ m_style.padding * 2.f, m_style.padding * 2.f };
  const sf::Vector2f centre = panel_centre( panel_size, display_size );
  const sf::Vector2f panel_min = centre - ( panel_size * 0.5f );
  const sf::Vector2f panel_max = centre + ( panel_size * 0.5f );
  constexpr float kPanelOutlineThickness = 2.f;

  begin_overlay_window( "##tooltip" );
  auto &draw_list = *ImGui::GetWindowDrawList();
  draw_list.AddRectFilled( panel_min, panel_max, to_imu32( m_style.fill_colour ) );
  // the SFML outline was drawn outside the panel, so grow the stroke outwards by half its thickness
  const float half = kPanelOutlineThickness * 0.5f;
  draw_list.AddRect( ImVec2( panel_min.x - half, panel_min.y - half ), ImVec2( panel_max.x + half, panel_max.y + half ),
                     to_imu32( m_style.line_colour ), 0.f, 0, kPanelOutlineThickness );
  draw_text( m_active->text, font_size, { centre.x, centre.y - ( text_size.y * 0.5f ) }, m_style.text_colour, TextAlign::CENTER );
  end_overlay_window();
}

} // namespace Game::Sys
