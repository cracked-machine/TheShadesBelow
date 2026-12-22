#include <Components/Crypt/RoomLavaPitCell.hpp>
#include <Components/Grave/Consequence.hpp>
#include <Components/Grave/MultiBlock.hpp>
#include <Components/Npc/Watchman.hpp>
#include <Components/Npc/WatchmanSearchlight.hpp>
#include <Components/Npc/Wisp.hpp>
#include <Components/Particle/SpriteOwner.hpp>
#include <Components/Persistent/DisplayResolution.hpp>
#include <Components/Persistent/NpcWatchmanConeHalfAngle.hpp>
#include <Components/Persistent/NpcWatchmanConeLength.hpp>
#include <Components/Persistent/NpcWatchmanConeOffset.hpp>
#include <Components/Persistent/WorldLightRadius.hpp>
#include <Components/Player/TorchRadius.hpp>
#include <Components/Position.hpp>
#include <Components/University/VisibilityMask.hpp>
#include <Components/University/Wall.hpp>
#include <Components/Village/Building.hpp>
#include <Components/Village/VisibilityMask.hpp>
#include <Components/ZOrderValue.hpp>
#include <Factory/AltarFactory.hpp>
#include <PathFinding/SpatialHashGrid.hpp>
#include <Shaders/UniformBuilder.hpp>
#include <Sprites/SpriteSheet.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderSystem.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Utils/Constants.hpp>
#include <Utils/Grid.hpp>
#include <Utils/Optimizations.hpp>
#include <Utils/Player.hpp>
#include <Utils/Sight.hpp>
#include <Utils/University.hpp>

#include <Shaders/NightStaticShader.hpp>

#include <algorithm>
#include <cmath>

namespace Game::Sprites
{

namespace
{
// Per-light-source colors, normalized (0..1) not 8-bit RGB — matches the frag shader's vec4 uniform format.
const sf::Glsl::Vec4 WARM_YELLOW{ 1.0f, 0.92f, 0.6f, 1.0f };
const sf::Glsl::Vec4 WARM_ORANGE{ 1.0f, 0.6f, 0.2f, 1.0f };
const sf::Glsl::Vec4 EERIE_BLUE{ 0.1f, 0.15f, 1.0f, 1.0f };
const sf::Glsl::Vec4 GHOST_GRAVE{ 0.6f, 0.f, 1.0f, 1.0f };
const sf::Glsl::Vec4 COOL_WHITE{ 0.8f, 0.85f, 1.0f, 1.0f };

// Time taken for the ghost grave lights to reach full strength after the player picks up the ElderFlute
const sf::Time kGhostGraveFadeIn = sf::seconds( 1.5f );

//! @brief How visible a Watchman's searchlight is, given where the Watchman stands: a Watchman inside a village building
//! or any university region (a room, or the corridors and antechambers) is only lit while the visibility mask shows that
//! building/region, fading with the mask. Watchmen outside village buildings or in university doorways are always fully visible.
//! @param reg The entt registry
//! @param npc_centre The Watchman's centre, in world pixels
//! @return 0 fully hidden, 1 fully shown
float searchlight_visibility( entt::registry &reg, const PathFinding::SpatialHashGrid *building_sm, sf::Vector2f npc_centre )
{
  for ( auto [mask_entt, mask_cmp] : reg.view<Cmp::Village::VisibilityMask>().each() )
  {
    for ( auto [building_entt, building_cmp] : reg.view<Cmp::Village::Building>().each() )
    {
      // as VisibilityMaskRenderSystem::find_player_building(): the whole outline, doorways included, is inside
      if ( not building_cmp.exterior().contains( npc_centre ) ) continue;
      return mask_cmp.building == building_entt ? mask_cmp.inside_fraction : 0.f;
    }
  }
  for ( auto [mask_entt, mask_cmp] : reg.view<Cmp::University::VisibilityMask>().each() )
  {
    if ( not building_sm ) continue;
    // as VisibilityMaskRenderSystem::update_university_mask(); NPCs in walls or doorways aren't dimmed
    const entt::entity structure = Utils::University::structure_at( reg, *building_sm, Utils::Grid::px_to_cell( npc_centre ) );
    if ( structure == entt::null ) continue;
    if ( Utils::University::fades_together( reg, structure ) ) return mask_cmp.corridor_visibility;
    const auto it = mask_cmp.room_visibility.find( structure );
    return it == mask_cmp.room_visibility.end() ? 0.f : it->second;
  }
  return 1.f;
}
} // namespace

void NightStaticShader::update( entt::registry &reg, sf::Time dt )
{
  m_timer += dt;
  sf::Vector2u display_size = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg );
  sf::Vector2f view_center = Sys::RenderSystem::get_world_view().getCenter();
  sf::Vector2f view_size = Sys::RenderSystem::get_world_view().getSize();
  sf::Vector2f view_top_left = { view_center.x - ( view_size.x / 2.f ), view_center.y - ( view_size.y / 2.f ) };

  std::vector<sf::Vector2f> torch_positions;
  std::vector<sf::Glsl::Vec4> torch_colors;
  // the player's own torch uses Cmp::TorchRadius; every other light uses Cmp::Persist::WorldLightRadius
  const float world_light_radius = Sys::PersistSystem::get<Cmp::Persist::WorldLightRadius>( reg ).get_value();
  int player_torch_index = -1;

  // add the radius for each flame particle sprite so the shader can render a circle of light
  for ( auto [torch_entt, particle_cmp] : reg.view<Cmp::Particle::SpriteOwner>().each() )
  {
    auto ps_tag = particle_cmp.sprite->get_tag();
    // an altar activated by an extra life glows until the extra life is spent and its particles are destroyed.
    // A graveyard altar activated for a key grave adds no light of its own: the shader takes each pixel's colour from
    // its strongest light, so a blue light amid the four corner flames would show as a hard-edged blue diamond
    const bool is_extra_life = ps_tag == Factory::Altar::kExtraLifeParticleTag;
    if ( not ps_tag.contains( "particle.flame" ) and not is_extra_life ) continue;
    if ( particle_cmp.sprite->get_view_type() != Cmp::Particle::ViewType::WORLD )
      continue; // skip UI-space particles (e.g. torch shown in inventory icon)
    torch_positions.push_back( particle_cmp.sprite->get_emitter_position() );
    // blue to match the altar's extra life particle effect
    torch_colors.push_back( is_extra_life ? EERIE_BLUE : WARM_YELLOW );
  }

  // light up the ghost graves while the player plays a usable ElderFlute
  if ( Utils::Player::is_elderflute_active( reg ) )
  {
    // fade the lights in via the color alpha, which the frag shader uses as the light's strength
    m_ghost_grave_fade = std::min( m_ghost_grave_fade + dt, kGhostGraveFadeIn );
    sf::Glsl::Vec4 ghost_grave_color = GHOST_GRAVE;
    ghost_grave_color.w *= m_ghost_grave_fade / kGhostGraveFadeIn;

    const int player_luck = Utils::Player::get_stats( reg ).luck();
    // pad the view by the light radius so a grave just off-screen still casts its light onto the screen.
    // The frag shader flickers the radius up to 10% larger (TORCH_EDGE_FLICKER_PERCENT), so pad for that too
    const float light_radius = world_light_radius * 1.1f;
    const sf::FloatRect lit_view_bounds(
        { view_top_left.x - light_radius, view_top_left.y - light_radius },
        { view_size.x + ( light_radius * 2.f ), view_size.y + ( light_radius * 2.f ) }
    );
    for ( auto [grave_entt, grave_mb, consequence] : reg.view<Cmp::Grave::MultiBlock, Cmp::Grave::Consequence>().each() )
    {
      if ( not Utils::is_visible_in_view( lit_view_bounds, grave_mb ) ) continue;
      if ( consequence.roll( player_luck ) != Cmp::Grave::Consequence::Type::NPC_TRAP ) continue;
      torch_positions.push_back( grave_mb.getCenter() );
      torch_colors.push_back( ghost_grave_color );
    }
  }
  else
  {
    // lights cut out as soon as the flute stops playing, is dropped or expires, and fade in from zero next time
    m_ghost_grave_fade = sf::Time::Zero;
  }

  // flame particle sprites are paused when torch is in inventory so we need to add the radius explicitly
  // a torch in hand, or a stowed one when Cmp::Persist::StowedTorchLit is on; only one light however many are lit
  if ( Utils::Player::has_lit_torch( reg ) )
  {
    player_torch_index = static_cast<int>( torch_positions.size() );
    torch_positions.push_back( Utils::Player::get_position( reg ).getCenter() );
    torch_colors.push_back( WARM_YELLOW );
  }

  for ( auto [npc_entt, npc_wisp_cmp, npc_pos_cmp] : reg.view<Cmp::Npc::Wisp, Cmp::Position>().each() )
  {
    torch_positions.push_back( npc_pos_cmp.getCenter() );
    torch_colors.push_back( EERIE_BLUE );
  }

  // add light for lavapit cells
  for ( auto [lava_entt, lava_cmp, zorder_cmp] : reg.view<Cmp::Crypt::RoomLavaPitCell, Cmp::ZOrderValue>().each() )
  {
    torch_positions.push_back( lava_cmp.getCenter() );
    torch_colors.push_back( WARM_ORANGE );
  }

  // Watchman searchlight cones — apex position + current sweep direction, computed each tick by
  // WatchmanSystem::update_searchlights so gameplay hit-testing and the rendered cone always agree
  std::vector<sf::Vector2f> npc_cone_positions;
  std::vector<sf::Vector2f> npc_cone_directions;
  std::vector<sf::Glsl::Vec4> npc_cone_colors;
  const sf::Vector2f cone_offset = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanConeOffset>( reg );
  const auto building_sm = m_building_sm.lock();
  for ( auto [npc_entt, watchman_cmp, npc_pos_cmp, searchlight_cmp] :
        reg.view<Cmp::Npc::Watchman, Cmp::Position, Cmp::Npc::WatchmanSearchlight>().each() )
  {
    // a Watchman hidden by the visibility mask (inside a building/room the player isn't in) casts no light
    const float visibility = searchlight_visibility( reg, building_sm.get(), npc_pos_cmp.getCenter() );
    if ( visibility <= 0.f ) continue;
    npc_cone_positions.push_back( npc_pos_cmp.getCenter() + cone_offset );
    npc_cone_directions.push_back( searchlight_cmp.cone_direction );
    sf::Glsl::Vec4 cone_color = COOL_WHITE;
    cone_color.w *= visibility;
    npc_cone_colors.push_back( cone_color );
  }

  const float cone_length = Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanConeLength>( reg ).get_value();
  if ( not npc_cone_positions.empty() ) update_blocker_texture( reg, { view_top_left, view_size }, cone_length );

  // float fear_amount = static_cast<float>( Utils::Player::get_stats( reg ).fear() ) / 100.f;
  float fear_amount = 0.f;

  Sprites::UniformBuilder{}
      .set( "resolution", sf::Vector2f{ display_size } )
      .set( "time", m_timer.asSeconds() )
      .set( "view_top_left", view_top_left )
      .set( "view_size", view_size )
      .set( "torch_count", static_cast<int>( torch_positions.size() ) )
      .set( "torch_world_pos", torch_positions )
      .set( "torch_color", torch_colors )
      .set( "torch_radius", Utils::Player::get_torch_light_radius( reg ) )
      .set( "light_radius", world_light_radius )
      .set( "player_torch_index", player_torch_index )
      .set( "npc_count", static_cast<int>( npc_cone_positions.size() ) )
      .set( "npc_positions", npc_cone_positions )
      .set( "npc_directions", npc_cone_directions )
      .set( "npc_color", npc_cone_colors )
      .set( "npc_torch_length", cone_length )
      .set( "npc_torch_angle", Sys::PersistSystem::get<Cmp::Persist::NpcWatchmanConeHalfAngle>( reg ).get_value() )
      .set( "fear", fear_amount )
      .set( "blackout", m_blackout )
      .apply( &get_shader() );

  // shader positioned off top-left of the world so the (now doubled) render texture extends
  // further left/up and further right/down, avoiding gaps at the map edges
  set_position( { -200, -100 } );
}

void NightStaticShader::update_blocker_texture( entt::registry &reg, const sf::FloatRect &view_bounds, float cone_length )
{
  const sf::Vector2f padding{ cone_length, cone_length };
  const sf::Vector2f padded_size = view_bounds.size + ( padding * 2.f );
  const sf::Vector2i origin = Utils::Grid::px_to_cell( view_bounds.position - padding ) - sf::Vector2i{ 1, 1 };
  // sized from the view alone, not its position, so the texture isn't resized as the camera scrolls across cells
  const sf::Vector2i size{
      static_cast<int>( std::ceil( padded_size.x / Constants::kGridSizePxF.x ) ) + 3,
      static_cast<int>( std::ceil( padded_size.y / Constants::kGridSizePxF.y ) ) + 3
  };
  const sf::IntRect cells{ origin, size };

  const sf::Vector2u texture_size( size );
  if ( m_blocker_texture.getSize() != texture_size and not m_blocker_texture.resize( texture_size ) )
  {
    SPDLOG_ERROR( "Failed to resize the searchlight blocker texture to {}x{}", size.x, size.y );
    // blocker_size of zero: the shader treats every cell as open
    m_shader.setUniform( "blocker_size", sf::Glsl::Ivec2{ 0, 0 } );
    return;
  }

  m_blocker_pixels.assign( static_cast<std::size_t>( size.x ) * static_cast<std::size_t>( size.y ) * 4, 0 );
  // red marks walls, green marks wall caps; a cell can hold both
  auto mark_cells = [&]( const std::vector<sf::FloatRect> &rects, std::size_t channel )
  {
    for ( const auto &rect : rects )
    {
      const sf::Vector2i cell = Utils::Grid::px_to_cell( rect.getCenter() );
      if ( not cells.contains( cell ) ) continue;
      const sf::Vector2i texel = cell - origin;
      m_blocker_pixels.at( ( static_cast<std::size_t>( ( texel.y * size.x ) + texel.x ) * 4 ) + channel ) = 255;
    }
  };
  const std::vector<sf::FloatRect> caps = Utils::Sight::collect_caps( reg );
  mark_cells( Utils::Sight::collect_blockers( reg ), 0 );
  mark_cells( caps, 1 );
  // the university's caps use their own sprite; a scene has either village or university caps, never both
  const bool university_caps = not reg.view<Cmp::University::WallCap>().empty();
  std::optional<float> &cap_gap = university_caps ? m_university_cap_gap : m_cap_gap;
  if ( not caps.empty() and not cap_gap )
  {
    const Sprites::SpriteSheet &cap_ss = university_caps ? Sys::SpriteStore::instance().get( "sprite.university.building.wall.cap" )
                                                         : Sys::SpriteStore::instance().get( "sprite.village.building.wall.cap" );
    cap_gap = static_cast<float>( cap_ss.top_gap( 0 ) );
  }
  m_blocker_texture.update( m_blocker_pixels.data() );

  // set directly rather than with UniformBuilder, which copies its values: the shader keeps a pointer to the texture
  m_shader.setUniform( "blocker_cells", m_blocker_texture );
  m_shader.setUniform( "blocker_origin", sf::Glsl::Ivec2{ origin } );
  m_shader.setUniform( "blocker_size", sf::Glsl::Ivec2{ size } );
  m_shader.setUniform( "cap_gap_px", cap_gap.value_or( 0.f ) );
  m_shader.setUniform( "blocker_cell_px", Constants::kGridSizePxF );
}

} // namespace Game::Sprites