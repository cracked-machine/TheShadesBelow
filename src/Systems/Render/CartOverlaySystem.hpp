#ifndef SRC_SYSTEMS_RENDER_CARTOVERLAYSYSTEM_HPP__
#define SRC_SYSTEMS_RENDER_CARTOVERLAYSYSTEM_HPP__

#include <Components/Cart/Barrel.hpp>
#include <Systems/Render/BarrelOverlayBase.hpp>

#include <SFML/System/Time.hpp>

#include <vector>

namespace Game::Sys
{

//! @brief While a cart has Cmp::Cart::BarrelOverlayOpen (the player is facing it, see CartHorseSystem), draws its barrel
//! row centred over the cart and kept on screen. Display only: it takes no input and does not pause gameplay.
class CartOverlaySystem : public BarrelOverlayBase
{
public:
  //! @brief Construct a new Cart Overlay System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  CartOverlaySystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank );

  //! @brief Draw the barrel row, if a cart's overlay is open.
  //! @param dt
  void update( sf::Time dt ) override;

private:
  //! @brief The barrels drawn this frame, kept to reuse its storage.
  std::vector<Cmp::Cart::Barrel> m_barrels;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_RENDER_CARTOVERLAYSYSTEM_HPP__
