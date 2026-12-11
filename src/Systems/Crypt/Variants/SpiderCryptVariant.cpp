#include <Systems/Crypt/Variants/SpiderCryptVariant.hpp>

#include <Components/LerpPosition.hpp>
#include <Components/Npc/Spider.hpp>
#include <Components/Persistent/CryptMaxSpiders.hpp>
#include <Components/Position.hpp>
#include <Systems/CryptSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Utils/Utils.hpp>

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

  // a spider between cells is mid-step: web the cell once it arrives
  auto &reg = m_crypt.reg();
  for ( auto [spider_entt, spider_cmp, pos_cmp] : reg.view<Cmp::Npc::Spider, Cmp::Position>( entt::exclude<Cmp::LerpPosition> ).each() )
  {
    m_crypt.add_cobweb_at( Utils::snap_to_grid( pos_cmp.position ) );
  }

  m_crypt.check_cobweb_slowdown();
}

void SpiderCryptVariant::on_passages_connected()
{
  const int per_room = Sys::PersistSystem::get<Cmp::Persist::CryptMaxSpiders>( m_crypt.reg() ).get_value();
  m_crypt.spawn_npc_per_open_room( Sys::NpcKey( "npc.cryptspider" ), per_room );
}

} // namespace Game::Sys::Crypt
