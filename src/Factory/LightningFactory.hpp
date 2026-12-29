#ifndef SRC_FACTORY_LIGHTNINGFACTORY_HPP__
#define SRC_FACTORY_LIGHTNINGFACTORY_HPP__

#include <Components/LightningColours.hpp>

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <entt/fwd.hpp>

namespace Game::Factory::Lightning
{

//! @brief How long each Cmp::LightningStrike of a bolt is shown. Only one strike is shown at a time (see
//!        Sys::RenderGameSystem::render_lightning_strike()), so a bolt of N strikes takes N times this to draw, and
//!        bolts created together are drawn one after another.
constexpr sf::Time kStrikeDuration = sf::milliseconds( 100 );

//! @brief Create a lightning bolt from `origin` to `target`: zig-zagging Cmp::LightningStrike entities, drawn one after
//!        another with a screen flash by Sys::RenderGameSystem::render_lightning_strike(). Plays no sound.
//! @param reg
//! @param origin World-space start of the bolt.
//! @param target World-space end of the bolt.
//! @param colours Its line and screen flash colours.
//! @param strike_count How many strikes it flickers through, each a fresh zig-zag shown for kStrikeDuration.
void create_strike( entt::registry &reg, sf::Vector2f origin, sf::Vector2f target, const Cmp::LightningColours &colours, int strike_count = 5 );

//! @brief Destroy every Cmp::LightningStrike whose time is up. Call every frame in a scene that creates strikes.
//! @param reg
void destroy_expired_strikes( entt::registry &reg );

} // namespace Game::Factory::Lightning

#endif // SRC_FACTORY_LIGHTNINGFACTORY_HPP__
