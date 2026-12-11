#include <Systems/Crypt/Variants/FixedCryptVariant.hpp>

#include <Audio/SoundBank.hpp>
#include <Components/Crypt/DarkTorch.hpp>
#include <Shaders/NightStaticShader.hpp>
#include <Systems/CryptSystem.hpp>
#include <Systems/ShaderSystem.hpp>
#include <Utils/Player.hpp>

#include <spdlog/spdlog.h>

namespace Game::Sys::Crypt
{

PassageConfig FixedCryptVariant::passage_config() const
{
  return PassageConfig{ .walk_type = ProcGen::WalkingType::DRUNK, .sparse_connections = false, .spike_traps = true };
}

void FixedCryptVariant::on_first_enter()
{
  auto uuid_map = m_crypt.build_non_obstacle_uuid_map();

  m_crypt.open_all_rooms();
  m_crypt.empty_open_rooms( uuid_map );
  m_crypt.create_room_borders( uuid_map );

  // the start room's own passages are carved now; the cached room-to-room network spawns over the next frames
  m_passages.connect_start_to_open_rooms( m_crypt.get_crypt_room_start().first );
  m_passages.open_passages();
  m_passages.connect_all_rooms();

  on_rooms_opened();

  m_crypt.sound_bank().get_effect( "crypt_room_shuffle" ).play();
}

void FixedCryptVariant::update( [[maybe_unused]] sf::Time dt )
{
  if ( m_chests_added or m_passages.is_connecting_all_rooms() ) return;
  m_crypt.add_chest_to_open_rooms( Utils::Player::get_position( m_crypt.reg() ) );
  m_chests_added = true;
  on_passages_connected();
}

void FixedCryptVariant::unlock_exit() { spawn_exit_npcs(); }

void FixedCryptVariant::lights_out()
{
  if ( auto night = Sys::ShaderSystem::find<Sprites::NightStaticShader>( m_crypt.reg(), "NightStatic" ) ) { night->get().set_blackout( 1.f ); }
  else { SPDLOG_WARN( "{} crypt: no NightStatic shader to put the lights out", name() ); }

  auto &reg = m_crypt.reg();
  reg.emplace_or_replace<Cmp::Crypt::DarkTorch>( reg.create() );
}

} // namespace Game::Sys::Crypt
