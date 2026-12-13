#include <Systems/Crypt/Variants/SpiderCryptVariant.hpp>

#include <Components/Npc/Wander.hpp>
#include <Components/Persistent/CryptMaxSpiders.hpp>
#include <Components/Persistent/CryptSpiderChaseRange.hpp>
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

  // every wanderer here is a spider: they chase from CryptSpiderChaseRange, applied each frame so the setting tunes live
  const int chase_range = Sys::PersistSystem::get<Cmp::Persist::CryptSpiderChaseRange>( m_crypt.reg() ).get_value();
  for ( auto [npc_entt, wander_cmp] : m_crypt.reg().view<Cmp::Npc::Wander>().each() )
  {
    wander_cmp.chase_range = chase_range;
  }
}

void SpiderCryptVariant::on_passages_connected()
{
  const int per_room = Sys::PersistSystem::get<Cmp::Persist::CryptMaxSpiders>( m_crypt.reg() ).get_value();
  m_crypt.spawn_npc_per_open_room( Sys::NpcKey( "npc.cryptspider" ), per_room );
}

} // namespace Game::Sys::Crypt
