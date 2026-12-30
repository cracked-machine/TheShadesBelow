#include <Components/AnimData.hpp>
#include <Components/NoRender.hpp>
#include <Components/Persistent/UniversityMaskHidesWalls.hpp>
#include <Components/Persistent/VillageMaskHidesWalls.hpp>
#include <Components/Position.hpp>
#include <Components/SceneSettings/CurrentScene.hpp>
#include <Components/University/ObjectiveRoom.hpp>
#include <Components/University/Room.hpp>
#include <Components/University/VisibilityMask.hpp>
#include <Components/Village/Building.hpp>
#include <Components/Village/VisibilityMask.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderGameSystem.hpp>
#include <Systems/Render/VisibilityMaskRenderSystem.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Systems/Stores/SystemStore.hpp>
#include <Utils/Obstacle.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Optimizations.hpp>
#include <Utils/Player.hpp>
#include <Utils/University.hpp>
#include <Utils/Utils.hpp>

#include <PathFinding/SpatialHashGrid.hpp>

#include <SFML/Graphics/VertexArray.hpp>
#include <entt/entity/registry.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace Game::Sys
{

VisibilityMaskRenderSystem::VisibilityMaskRenderSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank, Store &sys )
    : RenderSystem( reg, window, sound_bank ),
      m_sys( sys )
{
}

void VisibilityMaskRenderSystem::update( sf::Time dt )
{
  for ( auto [mask_entt, mask_cmp] : reg().view<Cmp::Village::VisibilityMask>().each() )
  {
    const bool inside = find_player_building( mask_cmp );
    update_fade( mask_cmp, inside, dt );
    reset_spans();
    fill_outside_spans();
    fill_inside_spans( mask_cmp );
    rebuild_vertices( mask_cmp );
  }
  for ( auto [mask_entt, mask_cmp] : reg().view<Cmp::University::VisibilityMask>().each() )
  {
    update_university_mask( mask_cmp, dt );
  }
}

void VisibilityMaskRenderSystem::draw( const Cmp::Village::VisibilityMask &mask_cmp )
{
  draw_world( mask_cmp.vertices );
  // a player flying over a roof must not be hidden by it
  if ( Utils::Player::is_flying_elevated( reg() ) )
  {
    m_sys.find<Store::Type::RenderGameSystem>().draw_animated_sprite( Utils::Player::get_entity( reg() ) );
  }
  else
  {
    draw_player_outside_building( mask_cmp );
    draw_player_over_hidden_walls( mask_cmp );
  }
}

void VisibilityMaskRenderSystem::draw( const Cmp::University::VisibilityMask &mask_cmp )
{
  draw_world( mask_cmp.vertices );
  if ( Utils::Player::is_flying_elevated( reg() ) )
  {
    m_sys.find<Store::Type::RenderGameSystem>().draw_animated_sprite( Utils::Player::get_entity( reg() ) );
  }
}

void VisibilityMaskRenderSystem::set_building_grid( const PathFinding::SpatialHashGridSharedPtr &building_sm )
{
  m_building_sm = building_sm;
}

void VisibilityMaskRenderSystem::update_university_mask( Cmp::University::VisibilityMask &mask_cmp, sf::Time dt )
{
  mask_cmp.vertices.clear();
  const auto building_sm = m_building_sm.lock();
  if ( not building_sm ) return;
  auto structure_at = [&]( sf::Vector2i cell ) { return Utils::University::structure_at( reg(), *building_sm, cell ); };

  // every structure the player's bounds overlap is shown, so stepping through a doorway never hides part of them
  constexpr sf::Vector2f kInset{ 0.01f, 0.01f };
  const Cmp::Position &player_pos = Utils::Player::get_position( reg() );
  const sf::Vector2f tl = player_pos.position + kInset;
  const sf::Vector2f br = player_pos.position + player_pos.size - kInset;
  std::array<entt::entity, 4> under_player{};
  std::ranges::transform(
      std::array{ tl, sf::Vector2f{ br.x, tl.y }, sf::Vector2f{ tl.x, br.y }, br },
      under_player.begin(),
      [&]( sf::Vector2f px ) { return structure_at( Utils::Grid::px_to_cell( px ) ); }
  );
  auto overlaps = [&]( entt::entity structure ) { return std::ranges::find( under_player, structure ) != under_player.end(); };
  // the corridors are shown while the player overlaps any of them, or stands squarely in a doorway
  // (on no structure at all)
  const bool corridors_shown = std::ranges::any_of(
                                   under_player,
                                   [&]( entt::entity e ) { return e != entt::null and Utils::University::fades_together( reg(), e ); }
                               ) or
                               std::ranges::all_of( under_player, []( entt::entity e ) { return e == entt::null; } );

  const float step = dt.asSeconds() / Cmp::University::VisibilityMask::kFadeSeconds;
  auto fade = [&]( float &visibility, bool shown )
  {
    if ( not mask_cmp.initialised ) { visibility = shown ? 1.f : 0.f; }
    else { visibility = std::clamp( visibility + ( shown ? step : -step ), 0.f, 1.f ); }
  };
  // drop the rooms a regenerated building no longer has
  std::erase_if( mask_cmp.room_visibility, [&]( const auto &entry ) { return not reg().valid( entry.first ); } );
  for ( const auto room_entt : reg().view<Cmp::University::Room>() )
  {
    fade( mask_cmp.room_visibility[room_entt], overlaps( room_entt ) );
  }
  for ( const auto room_entt : reg().view<Cmp::University::ObjectiveRoom>() )
  {
    fade( mask_cmp.room_visibility[room_entt], overlaps( room_entt ) );
  }
  fade( mask_cmp.corridor_visibility, corridors_shown );
  mask_cmp.initialised = true;

  set_view_cells();
  const bool hide_walls = Sys::PersistSystem::get<Cmp::Persist::UniversityMaskHidesWalls>( reg() ).get_value();
  // how visible a structure is; walls and doorways (no structure) have no visibility of their own
  auto structure_visibility = [&]( entt::entity structure )
  {
    if ( structure == entt::null ) return 0.f;
    if ( Utils::University::fades_together( reg(), structure ) ) return mask_cmp.corridor_visibility;
    const auto it = mask_cmp.room_visibility.find( structure );
    return it == mask_cmp.room_visibility.end() ? 0.f : it->second;
  };
  auto region_visibility = [&]( sf::Vector2i cell ) { return structure_visibility( structure_at( cell ) ); };
  // a wall or doorway cell is as visible as the most visible structure it borders, so the walls of the shown structures
  // stay shown. Without hide_walls, walls are never masked; the scene's own walls (the map's outer wall) never are.
  auto wall_alpha = [&]( sf::Vector2i cell )
  {
    if ( not hide_walls or Utils::University::is_scene_wall_at( reg(), *building_sm, cell ) ) return 0.f;
    float visibility = 0.f;
    for ( int dy = -1; dy <= 1; ++dy )
    {
      for ( int dx = -1; dx <= 1; ++dx )
      {
        visibility = std::max( visibility, region_visibility( cell + sf::Vector2i{ dx, dy } ) );
      }
    }
    return 1.f - visibility;
  };

  const float gap = cap_gap();
  const float full = Constants::kGridSizePxF.y;
  // the walls are drawn a cap's height above their cells, so each masked area's top edge is raised by that much
  const float cap_height = full - gap;
  std::vector<float> above_alpha( static_cast<std::size_t>( m_view_cells.size.x ), 0.f );
  for ( int cy = m_view_cells.position.y; cy < m_view_cells.position.y + m_view_cells.size.y; ++cy )
  {
    for ( int cx = m_view_cells.position.x; cx < m_view_cells.position.x + m_view_cells.size.x; ++cx )
    {
      const sf::Vector2i cell{ cx, cy };
      // what the cell itself holds: a structure's floor, or a wall/doorway
      const entt::entity structure = structure_at( cell );
      const float content_alpha = structure == entt::null ? wall_alpha( cell ) : 1.f - structure_visibility( structure );
      const sf::Vector2f cell_px = Utils::Grid::cell_to_px( cell );
      const float right = cell_px.x + Constants::kGridSizePxF.x;
      float &above = above_alpha.at( static_cast<std::size_t>( cx - m_view_cells.position.x ) );
      // nothing is drawn raised in a doorway, so the mask below mustn't reach up into it
      if ( not Utils::University::is_doorway_at( reg(), *building_sm, cell + sf::Vector2i{ 0, -1 } ) )
      {
        add_top_extension( mask_cmp.vertices, cell_px, right, cap_height, content_alpha, above );
      }
      if ( Utils::University::has_cap_at( reg(), *building_sm, cell ) )
      {
        // the cap of the wall below covers all but the top strip, and is as visible as that wall
        const float cap_alpha = wall_alpha( cell + sf::Vector2i{ 0, 1 } );
        add_quad( mask_cmp.vertices, cell_px, { right, cell_px.y + gap }, content_alpha );
        add_quad( mask_cmp.vertices, { cell_px.x, cell_px.y + gap }, { right, cell_px.y + full }, cap_alpha );
        above = cap_alpha;
      }
      else
      {
        add_quad( mask_cmp.vertices, cell_px, { right, cell_px.y + full }, content_alpha );
        above = content_alpha;
      }
    }
  }
}

bool VisibilityMaskRenderSystem::find_player_building( Cmp::Village::VisibilityMask &mask_cmp )
{
  // doorway cells count as inside; flying above the roof does not
  if ( Utils::Player::is_flying_elevated( reg() ) ) return false;

  const sf::Vector2f player_centre = Utils::Player::get_position( reg() ).getCenter();
  for ( auto [building_entt, building_cmp] : reg().view<Cmp::Village::Building>().each() )
  {
    if ( not building_cmp.exterior().contains( player_centre ) ) continue;
    mask_cmp.building = building_entt;
    return true;
  }
  return false;
}

void VisibilityMaskRenderSystem::update_fade( Cmp::Village::VisibilityMask &mask_cmp, bool inside, sf::Time dt )
{
  const float step = dt.asSeconds() / Cmp::Village::VisibilityMask::kFadeSeconds;
  if ( not mask_cmp.initialised ) { mask_cmp.inside_fraction = inside ? 1.f : 0.f; }
  else { mask_cmp.inside_fraction = std::clamp( mask_cmp.inside_fraction + ( inside ? step : -step ), 0.f, 1.f ); }
  mask_cmp.initialised = true;
}

void VisibilityMaskRenderSystem::set_view_cells()
{
  const sf::FloatRect view_bounds = Utils::calculate_view_bounds( s_world_view );
  const sf::Vector2i first = Utils::Grid::px_to_cell( view_bounds.position ) - sf::Vector2i{ 1, 1 };
  const sf::Vector2i last = Utils::Grid::px_to_cell( view_bounds.position + view_bounds.size ) + sf::Vector2i{ 1, 1 };
  m_view_cells = { first, last - first + sf::Vector2i{ 1, 1 } };
}

void VisibilityMaskRenderSystem::reset_spans()
{
  set_view_cells();
  const std::size_t cell_count = static_cast<std::size_t>( m_view_cells.size.x ) * static_cast<std::size_t>( m_view_cells.size.y );
  m_outside_spans.assign( cell_count, Span{} );
  m_inside_spans.assign( cell_count, Span{ 0.f, Constants::kGridSizePxF.y } );
}

void VisibilityMaskRenderSystem::fill_outside_spans()
{
  const bool hide_walls = Sys::PersistSystem::get<Cmp::Persist::VillageMaskHidesWalls>( reg() ).get_value();
  const float full = Constants::kGridSizePxF.y;
  for ( auto [building_entt, building_cmp] : reg().view<Cmp::Village::Building>().each() )
  {
    if ( hide_walls )
    {
      // the whole wall ring, and the north wall's caps in the row above (not the transparent strip above them)
      set_cells( m_outside_spans, building_cmp.exterior_cells(), Span{ 0.f, full } );
      const sf::IntRect footprint = building_cmp.footprint_cells();
      set_cap_gaps( m_outside_spans, building_cmp, { footprint.position, { footprint.size.x, 1 } }, Span{ cap_gap(), full } );
      continue;
    }
    const sf::IntRect interior = building_cmp.interior_cells();
    set_cells( m_outside_spans, interior, Span{ 0.f, full } );
    set_cap_gaps( m_outside_spans, building_cmp, interior, Span{ 0.f, cap_gap() } );
  }
}

void VisibilityMaskRenderSystem::fill_inside_spans( const Cmp::Village::VisibilityMask &mask_cmp )
{
  const auto *building_cmp = find_building( mask_cmp );
  if ( building_cmp == nullptr ) return;

  set_cells( m_inside_spans, building_cmp->exterior_cells(), Span{} );
  const sf::IntRect footprint = building_cmp->footprint_cells();
  set_cap_gaps( m_inside_spans, *building_cmp, { footprint.position, { footprint.size.x, 1 } }, Span{ 0.f, cap_gap() } );
}

void VisibilityMaskRenderSystem::set_cells( std::vector<Span> &spans, const sf::IntRect &cells, Span span ) const
{
  const auto visible = cells.findIntersection( m_view_cells );
  if ( not visible ) return;
  for ( int cy = visible->position.y; cy < visible->position.y + visible->size.y; ++cy )
  {
    for ( int cx = visible->position.x; cx < visible->position.x + visible->size.x; ++cx )
    {
      spans[cell_index( { cx, cy } )] = span;
    }
  }
}

void VisibilityMaskRenderSystem::set_cap_gaps(
    std::vector<Span> &spans, const Cmp::Village::Building &building_cmp, const sf::IntRect &cells, Span span
)
{
  if ( not cells.findIntersection( m_view_cells ) ) return;
  for ( auto cap_entt : building_cmp.m_cap_entities )
  {
    if ( not reg().valid( cap_entt ) or not reg().all_of<Cmp::Position, Cmp::AnimData>( cap_entt ) ) continue;
    // the cell the cap is drawn in, above its wall
    const sf::Vector2i cap_cell = Utils::Grid::px_to_cell( Utils::Obstacle::cap_drawn_rect( reg().get<Cmp::Position>( cap_entt ) ).position );
    if ( cells.contains( cap_cell ) and m_view_cells.contains( cap_cell ) ) spans[cell_index( cap_cell )] = span;
  }
}

void VisibilityMaskRenderSystem::rebuild_vertices( Cmp::Village::VisibilityMask &mask_cmp )
{
  mask_cmp.vertices.clear();
  // the walls are drawn a cap's height above their cells, so each masked area's top edge is raised by that much
  const float cap_height = Constants::kGridSizePxF.y - cap_gap();
  std::vector<float> above_alpha( static_cast<std::size_t>( m_view_cells.size.x ), 0.f );
  const float outside_alpha = 1.f - mask_cmp.inside_fraction;
  const float inside_alpha = mask_cmp.inside_fraction;
  for ( int cy = m_view_cells.position.y; cy < m_view_cells.position.y + m_view_cells.size.y; ++cy )
  {
    for ( int cx = m_view_cells.position.x; cx < m_view_cells.position.x + m_view_cells.size.x; ++cx )
    {
      const std::size_t idx = cell_index( { cx, cy } );
      const Span outside = m_outside_spans[idx];
      const Span inside = m_inside_spans[idx];
      const sf::Vector2f cell_px = Utils::Grid::cell_to_px( sf::Vector2i{ cx, cy } );
      const float right = cell_px.x + Constants::kGridSizePxF.x;

      // split the cell at every span edge: each slice is black where both masks cover it, else the covering mask's
      // share of the fade
      std::array<float, 6> edges{ 0.f, Constants::kGridSizePxF.y, outside.top, outside.bottom, inside.top, inside.bottom };
      std::ranges::sort( edges );
      float &above = above_alpha.at( static_cast<std::size_t>( cx - m_view_cells.position.x ) );
      bool first_slice = true;
      for ( std::size_t i = 0; i + 1 < edges.size(); ++i )
      {
        const float top = edges.at( i );
        const float bottom = edges.at( i + 1 );
        if ( bottom <= top ) continue;
        const float mid = ( top + bottom ) * 0.5f;
        const bool in_outside = mid > outside.top and mid < outside.bottom;
        const bool in_inside = mid > inside.top and mid < inside.bottom;
        const float alpha = ( in_outside ? outside_alpha : 0.f ) + ( in_inside ? inside_alpha : 0.f );
        if ( first_slice ) add_top_extension( mask_cmp.vertices, cell_px, right, cap_height, alpha, above );
        first_slice = false;
        add_quad( mask_cmp.vertices, { cell_px.x, cell_px.y + top }, { right, cell_px.y + bottom }, alpha );
        above = alpha;
      }
    }
  }
}

void VisibilityMaskRenderSystem::add_quad( sf::VertexArray &vertices, sf::Vector2f top_left, sf::Vector2f bottom_right, float alpha )
{
  if ( alpha <= 0.f or bottom_right.y <= top_left.y ) return;
  const sf::Color color( 0, 0, 0, static_cast<std::uint8_t>( std::lround( std::min( alpha, 1.f ) * 255.f ) ) );
  const sf::Vector2f top_right{ bottom_right.x, top_left.y };
  const sf::Vector2f bottom_left{ top_left.x, bottom_right.y };
  const std::array<sf::Vector2f, 6> corners{ top_left, top_right, bottom_left, bottom_left, top_right, bottom_right };
  for ( const auto &corner : corners )
  {
    vertices.append( sf::Vertex{ corner, color } );
  }
}

void VisibilityMaskRenderSystem::add_top_extension(
    sf::VertexArray &vertices, sf::Vector2f cell_px, float right, float height, float alpha, float above_alpha
)
{
  // the strip above is already drawn at above_alpha: blend over it so the result is alpha, not darker
  if ( alpha <= above_alpha or above_alpha >= 1.f ) return;
  add_quad( vertices, { cell_px.x, cell_px.y - height }, { right, cell_px.y }, ( alpha - above_alpha ) / ( 1.f - above_alpha ) );
}

void VisibilityMaskRenderSystem::draw_player_outside_building( const Cmp::Village::VisibilityMask &mask_cmp )
{
  // only the inside mask can cover the player
  if ( mask_cmp.inside_fraction <= 0.f ) return;
  const auto *building_cmp = find_building( mask_cmp );
  if ( building_cmp == nullptr ) return;
  const entt::entity player_entt = Utils::Player::get_entity( reg() );
  if ( reg().all_of<Cmp::NoRender>( player_entt ) or not reg().all_of<Cmp::Position, Cmp::AnimData>( player_entt ) ) return;

  // building exterior as fractions of the view, clipped to it: scissor rects must stay within 0..1
  const sf::FloatRect view_bounds = Utils::calculate_view_bounds( s_world_view );
  const sf::FloatRect exterior = building_cmp->exterior();
  const sf::Vector2f tl = view_fraction( view_bounds, exterior.position );
  const sf::Vector2f br = view_fraction( view_bounds, exterior.position + exterior.size );

  // clip to the areas above, below, left and right of the building, so the player still sorts behind its caps inside
  const std::array<sf::FloatRect, 4> strips{
      sf::FloatRect{ { 0.f, 0.f }, { 1.f, tl.y } },
      sf::FloatRect{ { 0.f, br.y }, { 1.f, 1.f - br.y } },
      sf::FloatRect{ { 0.f, tl.y }, { tl.x, br.y - tl.y } },
      sf::FloatRect{ { br.x, tl.y }, { 1.f - br.x, br.y - tl.y } }
  };
  auto &render_game_sys = m_sys.find<Store::Type::RenderGameSystem>();
  const sf::FloatRect previous_scissor = s_world_view.getScissor();
  for ( const auto &strip : strips )
  {
    if ( strip.size.x <= 0.f or strip.size.y <= 0.f ) continue;
    s_world_view.setScissor( strip );
    render_game_sys.draw_animated_sprite( player_entt );
  }
  s_world_view.setScissor( previous_scissor );
}

void VisibilityMaskRenderSystem::draw_player_over_hidden_walls( const Cmp::Village::VisibilityMask &mask_cmp )
{
  // only the outside mask hides walls, and only with the setting on
  if ( mask_cmp.inside_fraction >= 1.f or not Sys::PersistSystem::get<Cmp::Persist::VillageMaskHidesWalls>( reg() ).get_value() ) return;
  const entt::entity player_entt = Utils::Player::get_entity( reg() );
  if ( reg().all_of<Cmp::NoRender>( player_entt ) or not reg().all_of<Cmp::Position, Cmp::AnimData>( player_entt ) ) return;

  // a player standing beside a building overlaps its masked walls or caps: redraw the overlapping part over the mask
  const sf::FloatRect view_bounds = Utils::calculate_view_bounds( s_world_view );
  const sf::FloatRect player_bounds = reg().get<Cmp::Position>( player_entt );
  auto &render_game_sys = m_sys.find<Store::Type::RenderGameSystem>();
  const sf::FloatRect previous_scissor = s_world_view.getScissor();
  for ( auto [building_entt, building_cmp] : reg().view<Cmp::Village::Building>().each() )
  {
    const sf::FloatRect footprint = Utils::Grid::cell_to_px( building_cmp.footprint_cells() );
    if ( not footprint.findIntersection( player_bounds ) ) continue;
    const sf::Vector2f tl = view_fraction( view_bounds, footprint.position );
    const sf::Vector2f br = view_fraction( view_bounds, footprint.position + footprint.size );
    if ( br.x <= tl.x or br.y <= tl.y ) continue;
    s_world_view.setScissor( { tl, br - tl } );
    render_game_sys.draw_animated_sprite( player_entt );
  }
  s_world_view.setScissor( previous_scissor );
}

const Cmp::Village::Building *VisibilityMaskRenderSystem::find_building( const Cmp::Village::VisibilityMask &mask_cmp ) const
{
  return reg().valid( mask_cmp.building ) ? reg().try_get<Cmp::Village::Building>( mask_cmp.building ) : nullptr;
}

std::size_t VisibilityMaskRenderSystem::cell_index( sf::Vector2i cell ) const
{
  const sf::Vector2i offset = cell - m_view_cells.position;
  return ( static_cast<std::size_t>( offset.y ) * static_cast<std::size_t>( m_view_cells.size.x ) ) + static_cast<std::size_t>( offset.x );
}

sf::Vector2f VisibilityMaskRenderSystem::view_fraction( const sf::FloatRect &view_bounds, sf::Vector2f world_px )
{
  const sf::Vector2f fraction = ( world_px - view_bounds.position ).componentWiseDiv( view_bounds.size );
  return { std::clamp( fraction.x, 0.f, 1.f ), std::clamp( fraction.y, 0.f, 1.f ) };
}

float VisibilityMaskRenderSystem::cap_gap()
{
  const char *sprite = Utils::is_current_scene( reg(), Cmp::SceneSettings::SceneId::UNIVERSITY ) ? "sprite.university.building.wall.cap"
                                                                                                 : "sprite.village.building.wall.cap";
  if ( auto it = m_cap_gaps.find( sprite ); it != m_cap_gaps.end() ) return it->second;
  const auto gap = static_cast<float>( Sys::SpriteStore::instance().get( sprite ).top_gap( 0 ) );
  m_cap_gaps.emplace( sprite, gap );
  return gap;
}

} // namespace Game::Sys
