#ifndef SRC_COMPONENTS_DAMAGEPOPUP_HPP__
#define SRC_COMPONENTS_DAMAGEPOPUP_HPP__

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

#include <string>
#include <vector>

namespace Game::Cmp
{

//! @brief A floating damage number, shown when a weapon hit damages a plant or NPC, or a list of the player's recent stat
//! changes, see Sys::PlayerSystem::update_stat_popup() (Cmp::Persist::ShowDamageText). Lives on
//! its own entity, so it outlives a target killed by the hit. It has no Cmp::Position, so systems scanning positions
//! never see it. Drawn, aged and destroyed by HudOverlaySystem::render_damage_popups().
struct DamagePopup
{
  //! @brief Who took the damage: TARGET is the plant or NPC hit (a red "-N" from amount), PLAYER is the player (lines).
  enum class Kind
  {
    TARGET,
    PLAYER
  };

  //! @brief Who took the damage, see Kind.
  Kind kind{ Kind::TARGET };

  //! @brief World position the number rises from: the top-centre of the target when it was hit.
  sf::Vector2f world_pos;

  //! @brief The health points taken by the hit. TARGET only.
  float amount{ 0.f };

  //! @brief The lines drawn top to bottom, e.g. "-3", "+10 venom". PLAYER only.
  std::vector<std::string> lines;

  //! @brief Horizontal shift (world px) from world_pos, to move the lines clear of a TARGET popup they would overlap.
  //! Set by HudOverlaySystem::render_damage_popups() and kept, so the lines don't jump back once that popup fades. PLAYER only.
  float x_shift{ 0.f };

  //! @brief Time since the hit.
  sf::Time elapsed{ sf::Time::Zero };
};

} // namespace Game::Cmp

#endif // SRC_COMPONENTS_DAMAGEPOPUP_HPP__
