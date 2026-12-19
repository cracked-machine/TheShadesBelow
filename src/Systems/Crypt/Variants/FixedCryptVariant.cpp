#include <Systems/Crypt/Variants/FixedCryptVariant.hpp>

#include <Audio/SoundBank.hpp>
#include <Components/Crypt/DarkTorch.hpp>
#include <Components/Persistent/PlayerStartPosition.hpp>
#include <Components/Position.hpp>
#include <Shaders/NightStaticShader.hpp>
#include <Systems/CryptSystem.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/ProcGen/PassageSystem.hpp>
#include <Systems/ShaderSystem.hpp>
#include <Utils/Constants.hpp>

#include <spdlog/spdlog.h>

namespace Game::Sys::Crypt
{

PassageConfig FixedCryptVariant::passage_config() const
{
  return PassageConfig{ .walk_type = ProcGen::WalkingType::DRUNK, .sparse_connections = false, .spike_traps = true };
}

void FixedCryptVariant::post_generate()
{
  auto uuid_map = m_crypt.build_non_obstacle_uuid_map();

  m_crypt.open_all_rooms();
  m_crypt.empty_open_rooms( uuid_map );
  m_crypt.create_room_borders( uuid_map );

  // carve the whole passage network now, behind the loading screen, rather than over the first frames
  m_passages.connect_start_to_open_rooms( m_crypt.get_crypt_room_start().first );
  m_passages.open_passages();
  m_passages.connect_all_rooms();
  m_passages.finish_connecting_all_rooms();

  on_rooms_opened();

  // the player is only moved to the start position in CryptScene::on_enter(), so keep chests clear of that instead
  const Cmp::Position start_pos_cmp( Sys::PersistSystem::get<Cmp::Persist::PlayerStartPosition>( m_crypt.reg() ),
                                     Constants::kGridSizePxF );
  m_crypt.add_chest_to_open_rooms( start_pos_cmp );
  on_passages_connected();

  m_crypt.sound_bank().get_effect( "crypt_room_shuffle" ).play();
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
