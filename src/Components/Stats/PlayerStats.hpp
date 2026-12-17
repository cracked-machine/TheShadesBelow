#ifndef SRC_COMPONENTS_STATS_PLAYERSTATS_HPP__
#define SRC_COMPONENTS_STATS_PLAYERSTATS_HPP__

#include <Components/Stats/StatDeltas.hpp>
#include <algorithm>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Game::Cmp::Toxicity
{
class Toxidrome;
} // namespace Game::Cmp::Toxicity

namespace Game::Cmp
{
class BaseAction;

//! @brief Holds the player's core stats (health, fear, despair, infamy, toxicity, toxidrome), each
//! clamped to [0, 100], and applies BaseAction-derived modifiers to them.
class PlayerStats
{
public:
  //! @brief Construct a new Player Stats object with no toxidrome affliction.
  //! @param health Initial health value, clamped to [0, 100].
  //! @param fear Initial fear value, clamped to [0, 100].
  //! @param despair Initial despair value, clamped to [0, 100].
  //! @param infamy Initial infamy value, clamped to [0, 100].
  //! @param luck Initial luck value, clamped to [0, 100].
  PlayerStats( Stats::Health health, Stats::Fear fear, Stats::Despair despair, Stats::Infamy infamy, Stats::Luck luck );
  //! @brief Construct a new Player Stats object.
  //! @param health Initial health value, clamped to [0, 100].
  //! @param fear Initial fear value, clamped to [0, 100].
  //! @param despair Initial despair value, clamped to [0, 100].
  //! @param infamy Initial infamy value, clamped to [0, 100].
  //! @param luck Initial luck value, clamped to [0, 100].
  //! @param toxidrome Initial toxidrome affliction.
  PlayerStats( Stats::Health health, Stats::Fear fear, Stats::Despair despair, Stats::Infamy infamy, Stats::Luck luck,
               Cmp::Toxicity::Toxidrome toxidrome );
  //! @brief Destroy the Player Stats object.
  ~PlayerStats();

  PlayerStats( const PlayerStats &other );
  PlayerStats &operator=( const PlayerStats &other );
  PlayerStats( PlayerStats &&other ) noexcept;
  PlayerStats &operator=( PlayerStats &&other ) noexcept;

  //! @brief Get the player's current health.
  //! @return int Health value, in [0, 100].
  [[nodiscard]] int health() const { return m_health; }
  //! @brief Whether the player's health is at its maximum (100).
  [[nodiscard]] bool is_full_health() const { return m_health >= 100; }
  //! @brief Get the player's current fear.
  //! @return int Fear value, in [0, 100].
  [[nodiscard]] int fear() const { return m_fear; }
  //! @brief Get the player's current despair.
  //! @return int Despair value, in [0, 100].
  [[nodiscard]] int despair() const { return m_despair; }
  //! @brief Get the player's current infamy.
  //! @return int Infamy value, in [0, 100].
  [[nodiscard]] int infamy() const { return m_infamy; }
  //! @brief Get the player's current toxicity.
  //! @return int Toxicity value, in [0, 100].
  [[nodiscard]] int luck() const { return m_luck; }
  //! @brief Get the player's current toxidrome affliction.
  //! @return Stats::toxidrome The toxidrome type and its tick interval.
  [[nodiscard]] const Cmp::Toxicity::Toxidrome &toxidrome() const;

  //! @brief Cures the player's toxidromes over time (e.g. between levels). Reduces
  //! every active toxidrome's own toxicity contribution by up to `amount`, removing any that reach
  //! zero, and reduces the toxicity stat by the total actually removed.
  //! @param amount Maximum reduction applied to each active toxidrome's own toxicity value.
  void decay_all_toxidrome( int amount );

  //! @brief Set whether toxidrome increases are ignored. Mirrors Cmp::Player::ToxicImmunity, see PlayerSystem.
  //! @param immune true to make every positive toxidrome delta in apply() a no-op
  void set_toxic_immune( bool immune ) { m_toxic_immune = immune; }
  //! @brief Whether toxidrome increases are currently ignored.
  //! @return true if the player is immune to toxidrome increases
  [[nodiscard]] bool is_toxic_immune() const { return m_toxic_immune; }

  //! @brief Update the player stats with the BaseAction object.
  //! @note BaseAction: health, fear, despair, infamy, luck, toxidrome. Each toxidrome carried by the
  //! action is merged into the player's existing set individually (an excluded one instead fights the
  //! opposing toxidrome down and takes over once it's gone, per Cmp::Toxicity::Toxidrome::apply), rather
  //! than replacing the player's whole set outright. A negative toxidrome delta reduces (cures) the
  //! matching active toxidrome, removing it at zero.
  //! @param action The stat modifier to apply.
  void apply( const BaseAction &action );

  //! @brief Whether any stat changed since the last take_pending_lines() or clear_pending().
  [[nodiscard]] bool has_pending() const;
  //! @brief The stat changes applied since the last call (or clear_pending()), one line per stat, e.g. "-3 health",
  //! "+2 fear", "+10 venom", then forget them. These are the actions' own deltas, not the clamped change: +10 health at
  //! full health still gives "+10 health". Changes that cancel out give no line.
  //! Shown above the player by Sys::PlayerSystem, see Utils::Player::spawn_player_stat_popup().
  //! @return std::vector<std::string> The lines, empty if nothing changed.
  [[nodiscard]] std::vector<std::string> take_pending_lines();
  //! @brief Forget the recorded stat changes, e.g. after a reset that shouldn't be shown to the player.
  void clear_pending();

private:
  //! @brief Change applied to each stat since the last take_pending_lines()/clear_pending(). Not copied: a copy starts clean.
  struct PendingDeltas
  {
    int health{ 0 };
    int fear{ 0 };
    int despair{ 0 };
    int infamy{ 0 };
    int luck{ 0 };
    //! @brief Toxidrome name and net change, in the order first changed.
    std::vector<std::pair<std::string_view, int>> toxidrome;
  };

  //! @brief Add delta to the pending change of the named toxidrome.
  void add_pending_toxidrome( std::string_view name, int delta );

  //! @brief Add the difference between two Toxidrome::named_values() snapshots to m_pending (decay_all_toxidrome()).
  void record_toxidrome_change( const std::vector<std::pair<std::string_view, int>> &before );

  //! @brief See PendingDeltas.
  PendingDeltas m_pending;

  //! @brief The player's current health, in [0, 100].
  int m_health{ 0 };
  //! @brief The player's current fear, in [0, 100].
  int m_fear{ 0 };
  //! @brief The player's current despair, in [0, 100].
  int m_despair{ 0 };
  //! @brief The player's current infamy, in [0, 100].
  int m_infamy{ 0 };
  //! @brief The player's current luck, in [0, 100].
  int m_luck{ 50 };
  //! @brief The player's current toxidrome affliction. Never null; held behind a pointer only so this
  //! header need not include Toxidrome.hpp. Copy/move are hand-written in the .cpp (deep-copy for
  //! copy, pointer-steal for move) to keep PlayerStats copy-constructible (RegistryTransfer relies on
  //! generically copying this component across scene transitions).
  std::unique_ptr<Cmp::Toxicity::Toxidrome> m_toxidrome;
  //! @brief While true, positive toxidrome deltas are ignored (cures still apply). Mirrors Cmp::Player::ToxicImmunity.
  bool m_toxic_immune{ false };
};

} // namespace Game::Cmp

#endif // SRC_COMPONENTS_STATS_PLAYERSTATS_HPP__
