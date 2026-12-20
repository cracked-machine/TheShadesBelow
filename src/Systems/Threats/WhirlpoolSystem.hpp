#ifndef SRC_SYSTEMS_THREATS_WHIRLPOOLSYSTEM_HPP__
#define SRC_SYSTEMS_THREATS_WHIRLPOOLSYSTEM_HPP__

#include <Systems/Threats/AttractorSystem.hpp>

namespace Game::Sys
{

//! @brief The Flooded crypt's whirlpools (Cmp::Crypt::Whirlpool, placed by Sys::CryptSystem::add_whirlpools()). Their
//! gravity well and capture tracking come from AttractorSystem.
//! @todo Decide what a whirlpool does to an actor it captures; for now it only holds them at its centre.
class WhirlpoolSystem final : public AttractorSystem<Cmp::Crypt::Whirlpool>
{
public:
  //! @brief Construct a new Whirlpool System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  WhirlpoolSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Track the actors captured by a whirlpool, see AttractorSystem::update_captures().
  void update();

private:
  friend class AttractorSystem<Cmp::Crypt::Whirlpool>;

  //! @brief AttractorSystem hook: an actor has entered a whirlpool's footprint.
  //! @param actor The captured actor.
  //! @param attractor The whirlpool entity.
  void on_captured( entt::entity actor, entt::entity attractor );

  //! @brief AttractorSystem hook: an actor has left a whirlpool's footprint.
  //! @param actor The released actor.
  void on_released( entt::entity actor );
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_THREATS_WHIRLPOOLSYSTEM_HPP__
