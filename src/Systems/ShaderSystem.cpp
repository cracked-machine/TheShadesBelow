#include <Components/NoRender.hpp>
#include <Components/Player/CameraHold.hpp>
#include <Shaders/IShaderSprite.hpp>
#include <Systems/ShaderSystem.hpp>

namespace Game::Sys
{

ShaderSystem::ShaderSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : BaseSystem( reg, window, sound_bank )
{
}

std::vector<entt::entity> ShaderSystem::add_to_registry( Cmp::Shader::SpriteOwner owner, Cmp::ZOrderValue zorder )
{
  std::vector<entt::entity> entt_list;

  auto entt = reg().create();
  reg().emplace<Cmp::Shader::SpriteOwner>( entt, std::move( owner ) );
  reg().emplace<Cmp::ZOrderValue>( entt, zorder );
  entt_list.push_back( entt );
  SPDLOG_DEBUG( "Created ShaderSprite {}", static_cast<uint32_t>( entt ) );

  return entt_list;
}

bool ShaderSystem::get_disabled( const entt::registry &reg, entt::entity shader_entt ) { return reg.all_of<Cmp::NoRender>( shader_entt ); }

void ShaderSystem::set_disabled( entt::registry &reg, entt::entity shader_entt, bool disabled )
{
  if ( disabled ) { reg.emplace_or_replace<Cmp::NoRender>( shader_entt ); }
  else { reg.remove<Cmp::NoRender>( shader_entt ); }
}

void ShaderSystem::update( sf::Time dt, bool paused )
{
  // freeze the effects along with the camera, otherwise the player-tracking shaders jump ahead of the view
  if ( not reg().view<Cmp::Player::CameraHold>().empty() ) return;

  for ( auto [entt, owner] : reg().view<Cmp::Shader::SpriteOwner>().each() )
  {
    if ( paused and not owner.sprite->runs_while_paused() ) continue;
    owner.sprite->update( reg(), dt );
  }
}

} // namespace Game::Sys