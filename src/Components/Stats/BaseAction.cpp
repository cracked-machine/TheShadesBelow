#include <Components/Random.hpp>
#include <Components/Stats/ActionReward.hpp>
#include <Components/Stats/BaseAction.hpp>
#include <Components/Stats/SideEffects.hpp>
#include <Components/Stats/PlayerStats.hpp>
#include <Components/Toxicity/Toxidrome.hpp>
#include <algorithm>
#include <numeric>
#include <utility>

namespace Game::Cmp
{

namespace
{
//! @brief Chance [0, 1] of an effect firing: luck raises the odds of good effects and lowers the odds of bad ones, see
//! Cmp::Probability for the curve.
float luck_chance( const Probability &probability, int player_luck, bool good_for_player )
{
  using Kind = Probability::Kind;
  if ( probability.kind == Kind::ALWAYS ) return 1.f;
  const float base = probability.kind == Kind::PERCENT ? static_cast<float>( probability.percent ) / 100.f : 0.5f;
  // a bad effect follows the same curve with the luck reversed
  const float luck = static_cast<float>( std::clamp( good_for_player ? player_luck : 100 - player_luck, 0, 100 ) );
  constexpr float kNeutralLuck = 50.f;
  if ( luck <= kNeutralLuck ) return base * luck / kNeutralLuck;
  return base + ( ( 1.f - base ) * ( luck - kNeutralLuck ) / kNeutralLuck );
}
} // namespace

float SpawnNpcEffect::chance( int player_luck ) const { return luck_chance( probability, player_luck, /*good_for_player=*/false ); }
float LightningEffect::chance( int player_luck ) const { return luck_chance( probability, player_luck, /*good_for_player=*/false ); }
float EmbersEffect::chance( int player_luck ) const { return luck_chance( probability, player_luck, /*good_for_player=*/false ); }
// npc-only effects (slow/drunk/repel) help the player; anything touching the player's own movement hinders them
float MovementEffect::chance( int player_luck ) const { return luck_chance( probability, player_luck, /*good_for_player=*/not player ); }
float ToxicImmunityEffect::chance( int player_luck ) const { return luck_chance( probability, player_luck, /*good_for_player=*/true ); }
float KillNpcEffect::chance( int player_luck ) const { return luck_chance( probability, player_luck, /*good_for_player=*/true ); }

bool KillNpcEffect::targets( const Sys::NpcKey &npc_type ) const { return npc_types.empty() or std::ranges::find( npc_types, npc_type ) != npc_types.end(); }

bool SpawnNpcEffect::roll( int player_luck ) const { return Cmp::RandomFloat( 0.f, 1.f ).gen() < chance( player_luck ); }

bool SpawnNpcEffect::condition_met( const PlayerStats &stats ) const
{
  if ( not condition ) return true;
  const auto &toxidrome = stats.toxidrome();
  const auto current = [&]() -> int
  {
    using Stat = Condition::Stat;
    switch ( condition->stat )
    {
      case Stat::HEALTH: return stats.health();
      case Stat::FEAR: return stats.fear();
      case Stat::DESPAIR: return stats.despair();
      case Stat::INFAMY: return stats.infamy();
      case Stat::LUCK: return stats.luck();
      case Stat::TOXIDROME:
      {
        // an inactive toxidrome counts as zero toxicity
        const auto it = std::find_if( toxidrome.begin(), toxidrome.end(), [&]( const auto &entry ) { return entry.first == condition->toxidrome_id; } );
        return it == toxidrome.end() ? 0 : it->second;
      }
      case Stat::ALL_TOXIDROMES:
        return std::accumulate( toxidrome.begin(), toxidrome.end(), 0, []( int sum, const auto &entry ) { return sum + entry.second; } );
    }
    return 0;
  }();
  return current == condition->value;
}
bool LightningEffect::roll( int player_luck ) const { return Cmp::RandomFloat( 0.f, 1.f ).gen() < chance( player_luck ); }
bool EmbersEffect::roll( int player_luck ) const { return Cmp::RandomFloat( 0.f, 1.f ).gen() < chance( player_luck ); }
bool MovementEffect::roll( int player_luck ) const { return Cmp::RandomFloat( 0.f, 1.f ).gen() < chance( player_luck ); }
bool ToxicImmunityEffect::roll( int player_luck ) const { return Cmp::RandomFloat( 0.f, 1.f ).gen() < chance( player_luck ); }
bool KillNpcEffect::roll( int player_luck ) const { return Cmp::RandomFloat( 0.f, 1.f ).gen() < chance( player_luck ); }

BaseAction::BaseAction( Stats::Health health, Stats::Fear fear, Stats::Despair despair, Stats::Infamy infamy, Stats::Luck luck, Stats::Tick tick )
    : BaseAction( health, fear, despair, infamy, luck, tick, Cmp::Toxicity::Toxidrome{} )
{
}

BaseAction::BaseAction( Stats::Health health, Stats::Fear fear, Stats::Despair despair, Stats::Infamy infamy, Stats::Luck luck, Stats::Tick tick,
                        Cmp::Toxicity::Toxidrome toxidrome )
    : BaseAction( health, fear, despair, infamy, luck, tick, std::move( toxidrome ), SideEffects{} )
{
}

BaseAction::BaseAction( Stats::Health health, Stats::Fear fear, Stats::Despair despair, Stats::Infamy infamy, Stats::Luck luck, Stats::Tick tick,
                        Cmp::Toxicity::Toxidrome toxidrome, SideEffects side_effects )
    : BaseAction( health, fear, despair, infamy, luck, tick, std::move( toxidrome ), std::move( side_effects ), ActionRewards{} )
{
}

BaseAction::BaseAction( Stats::Health health, Stats::Fear fear, Stats::Despair despair, Stats::Infamy infamy, Stats::Luck luck, Stats::Tick tick,
                        Cmp::Toxicity::Toxidrome toxidrome, SideEffects side_effects, ActionRewards rewards )
    : m_health( health.value ),
      m_fear( fear.value ),
      m_despair( despair.value ),
      m_infamy( infamy.value ),
      m_luck( luck.value ),
      m_toxidrome( std::make_shared<const Cmp::Toxicity::Toxidrome>( std::move( toxidrome ) ) ),
      m_side_effects( std::make_shared<const SideEffects>( std::move( side_effects ) ) ),
      m_rewards( std::make_shared<const ActionRewards>( std::move( rewards ) ) ),
      m_tick( tick.value )
{
}

BaseAction::~BaseAction() = default;

BaseAction::BaseAction( const BaseAction &other ) = default;
BaseAction &BaseAction::operator=( const BaseAction &other ) = default;
BaseAction::BaseAction( BaseAction &&other ) noexcept = default;
BaseAction &BaseAction::operator=( BaseAction &&other ) noexcept = default;

const Cmp::Toxicity::Toxidrome &BaseAction::toxidrome() const { return *m_toxidrome; }

void BaseAction::remove_stat_effects()
{
  m_health = 0;
  m_fear = 0;
  m_despair = 0;
  m_infamy = 0;
  m_luck = 0;
  m_toxidrome = std::make_shared<const Cmp::Toxicity::Toxidrome>();
}
const SideEffects &BaseAction::side_effects() const { return *m_side_effects; }
const ActionRewards &BaseAction::rewards() const { return *m_rewards; }

std::optional<ActionReward> BaseAction::reward() const
{
  if ( m_rewards->empty() ) return std::nullopt;
  return m_rewards->front();
}

std::optional<ActionReward> BaseAction::reward( Altar::Kind location ) const
{
  std::optional<ActionReward> any_location;
  for ( const auto &reward : *m_rewards )
  {
    if ( reward.location == location ) return reward;
    if ( not reward.location ) any_location = reward;
  }
  return any_location;
}

bool BaseAction::is_zero() const
{
  return m_health == 0 and m_fear == 0 and m_despair == 0 and m_infamy == 0 and m_luck == 0 and m_toxidrome->begin() == m_toxidrome->end() and
         m_side_effects->empty() and m_rewards->empty();
}

} // namespace Game::Cmp
