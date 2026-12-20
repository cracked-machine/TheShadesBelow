#include <Systems/Threats/WhirlpoolSystem.hpp>

#include <spdlog/spdlog.h>

namespace Game::Sys
{

WhirlpoolSystem::WhirlpoolSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
    : AttractorSystem( reg, window, sound_bank )
{
  SPDLOG_DEBUG( "WhirlpoolSystem initialized" );
}

void WhirlpoolSystem::update() { update_captures(); }

void WhirlpoolSystem::on_captured( [[maybe_unused]] entt::entity actor, [[maybe_unused]] entt::entity attractor )
{
  // TODO: whirlpool outcome
  SPDLOG_DEBUG( "Entity {} captured by whirlpool {}", static_cast<uint32_t>( actor ), static_cast<uint32_t>( attractor ) );
}

void WhirlpoolSystem::on_released( [[maybe_unused]] entt::entity actor )
{
  // TODO: whirlpool outcome
  SPDLOG_DEBUG( "Entity {} released by whirlpool", static_cast<uint32_t>( actor ) );
}

} // namespace Game::Sys
