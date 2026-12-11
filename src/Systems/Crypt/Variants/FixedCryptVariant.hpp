#ifndef SRC_SYSTEMS_CRYPT_VARIANTS_FIXEDCRYPTVARIANT_HPP__
#define SRC_SYSTEMS_CRYPT_VARIANTS_FIXEDCRYPTVARIANT_HPP__

#include <Systems/Crypt/Variants/CryptVariant.hpp>

namespace Game::Sys::Crypt
{

//! @brief Base for crypts whose layout never changes: every room is open and connected from the start, there is no
//! shuffling, no lava and no levers, and every room has a chest. The player just reaches the objective and gets back out. Subclasses add their
//! own twist in on_rooms_opened(), or ask CryptScene for a spreading hazard (see CryptVariant::spreading_hazard()).
class FixedCryptVariant : public CryptVariant
{
public:
  using CryptVariant::CryptVariant;

  //! @brief Rooms may receive several passages, giving a denser network
  [[nodiscard]] PassageConfig passage_config() const override;

  //! @brief Open and connect every room, then on_rooms_opened()
  void on_first_enter() override;

  //! @brief Add a chest to every open room once the passage network has finished spawning, so no chest lands where a
  //! passage breaks through a room's wall
  //! @param dt Time elapsed since the last frame
  void update( sf::Time dt ) override;

  //! @brief No-op: the end room is already connected
  void unlock_objective() override {}

  //! @brief Every room is already open: just spawn the exit wave
  void unlock_exit() override;

protected:
  //! @brief Called at the end of on_first_enter(), once every room is open. Default: nothing.
  virtual void on_rooms_opened() {}

  //! @brief Called once from update(), right after the room chests are added, when the passage network has finished
  //! spawning and the navmesh is settled. Default: nothing.
  virtual void on_passages_connected() {}

  //! @brief Put the whole crypt in total darkness: the night is fully opaque outside torches and other lights
  //! (see Sprites::NightStaticShader::set_blackout()), and the player's torch reaches further to compensate
  //! (Cmp::Crypt::DarkTorch, Cmp::Persist::CryptDarkTorchRadiusScale); NPCs treat the wider circle as lit.
  void lights_out();

private:
  //! @brief The room chests have been placed, see update()
  bool m_chests_added{ false };
};

} // namespace Game::Sys::Crypt

#endif // SRC_SYSTEMS_CRYPT_VARIANTS_FIXEDCRYPTVARIANT_HPP__
