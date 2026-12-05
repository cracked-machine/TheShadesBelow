#include <Audio/SoundBank.hpp>
#include <SceneControl/Scenes/GameCompleteScene.hpp>
#include <Systems/FootstepSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderMenuSystem.hpp>
#include <Systems/Stores/SystemStore.hpp>

namespace Game::Scene
{

void GameCompleteScene::on_init() { SPDLOG_DEBUG( "Initializing {}", get_name() ); }

void GameCompleteScene::on_enter()
{
  SPDLOG_DEBUG( "Entering {}", get_name() );
  auto &persistent_sys = m_sys.find<Sys::Store::Type::PersistSystem>();
  persistent_sys.initialize_component_registry();
  persistent_sys.load_state();
  m_sound_bank.stop_all();
}

void GameCompleteScene::on_exit()
{
  SPDLOG_DEBUG( "Exiting {}", get_name() );
  m_sys.find<Sys::Store::Type::FootstepSystem>().stop_footsteps_sound();
  m_reg.clear();
}

void GameCompleteScene::do_update( [[maybe_unused]] sf::Time dt )
{
  m_sys.find<Sys::Store::Type::RenderMenuSystem>().render_game_complete_screen();
}

entt::registry &GameCompleteScene::registry() { return m_reg; }

} // namespace Game::Scene
