#include <Systems/Crypt/Variants/SpiderCryptVariant.hpp>

#include <Components/Persistent/CryptMaxSpiders.hpp>
#include <Systems/CryptSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>

namespace Game::Sys::Crypt
{

PassageConfig SpiderCryptVariant::passage_config() const
{
  auto config = FixedCryptVariant::passage_config();
  config.spike_traps = false;
  return config;
}

void SpiderCryptVariant::update( sf::Time dt )
{
  FixedCryptVariant::update( dt );
  // the spiders spin the cobwebs themselves (Cmp::Npc::WebSpinner, see NpcSystem::update_web_spinners)
  m_crypt.check_cobweb_slowdown();
}

void SpiderCryptVariant::on_passages_connected()
{
  const int per_room = Sys::PersistSystem::get<Cmp::Persist::CryptMaxSpiders>( m_crypt.reg() ).get_value();
  m_crypt.spawn_npc_per_open_room( Sys::NpcKey( "npc.cryptspider" ), per_room );
}

} // namespace Game::Sys::Crypt
