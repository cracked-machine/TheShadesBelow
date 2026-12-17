#include <Components/Stats/BaseAction.hpp>
#include <Components/Stats/PlayerStats.hpp>
#include <Components/Toxicity/Toxidrome.hpp>
#include <format>
#include <spdlog/spdlog.h>
#include <utility>

namespace Game::Cmp
{

namespace
{
// a moved-from PlayerStats has no toxidrome: copy it as an empty one rather than dereferencing null
std::unique_ptr<Cmp::Toxicity::Toxidrome> copy_toxidrome( const std::unique_ptr<Cmp::Toxicity::Toxidrome> &toxidrome )
{
  return std::make_unique<Cmp::Toxicity::Toxidrome>( toxidrome ? *toxidrome : Cmp::Toxicity::Toxidrome{} );
}
} // namespace

PlayerStats::PlayerStats( Stats::Health health, Stats::Fear fear, Stats::Despair despair, Stats::Infamy infamy, Stats::Luck luck )
    : PlayerStats( health, fear, despair, infamy, luck, Cmp::Toxicity::Toxidrome{} )
{
}

PlayerStats::PlayerStats( Stats::Health health, Stats::Fear fear, Stats::Despair despair, Stats::Infamy infamy, Stats::Luck luck,
                          Cmp::Toxicity::Toxidrome toxidrome )
    : m_health( std::clamp( health.value, 0, 100 ) ),
      m_fear( std::clamp( fear.value, 0, 100 ) ),
      m_despair( std::clamp( despair.value, 0, 100 ) ),
      m_infamy( std::clamp( infamy.value, 0, 100 ) ),
      m_luck( std::clamp( luck.value, 0, 100 ) ),
      m_toxidrome( std::make_unique<Cmp::Toxicity::Toxidrome>( std::move( toxidrome ) ) )
{
}

PlayerStats::~PlayerStats() = default;

PlayerStats::PlayerStats( const PlayerStats &other )
    : m_health( other.m_health ),
      m_fear( other.m_fear ),
      m_despair( other.m_despair ),
      m_infamy( other.m_infamy ),
      m_luck( other.m_luck ),
      m_toxidrome( copy_toxidrome( other.m_toxidrome ) ),
      m_toxic_immune( other.m_toxic_immune )
{
}

PlayerStats &PlayerStats::operator=( const PlayerStats &other )
{
  if ( this == &other ) return *this;
  m_health = other.m_health;
  m_fear = other.m_fear;
  m_despair = other.m_despair;
  m_infamy = other.m_infamy;
  m_luck = other.m_luck;
  m_toxidrome = copy_toxidrome( other.m_toxidrome );
  m_toxic_immune = other.m_toxic_immune;
  m_pending = PendingDeltas{};
  return *this;
}

PlayerStats::PlayerStats( PlayerStats &&other ) noexcept = default;
PlayerStats &PlayerStats::operator=( PlayerStats &&other ) noexcept = default;

const Cmp::Toxicity::Toxidrome &PlayerStats::toxidrome() const { return *m_toxidrome; }

void PlayerStats::decay_all_toxidrome( int amount )
{
  const auto before = m_toxidrome->named_values();
  m_toxidrome->decay_all( amount );
  record_toxidrome_change( before );
}

void PlayerStats::apply( const BaseAction &action )
{
  // record the action's own deltas for the popup above the player, not the clamped change: +10 health at full health
  // still shows "+10 health"
  const auto apply_clamped = []( int &stat, int delta, int &pending )
  {
    stat = std::clamp( stat + delta, 0, 100 );
    pending += delta;
  };
  apply_clamped( m_health, action.health(), m_pending.health );
  apply_clamped( m_fear, action.fear(), m_pending.fear );
  apply_clamped( m_despair, action.despair(), m_pending.despair );
  apply_clamped( m_infamy, action.infamy(), m_pending.infamy );
  apply_clamped( m_luck, action.luck(), m_pending.luck );

  for ( const auto &[id, toxicity_delta] : action.toxidrome() )
  {
    // toxic immunity blocks increases only; cures still apply
    if ( m_toxic_immune and toxicity_delta > 0 ) continue;
    if ( m_toxidrome->apply( id, toxicity_delta ) ) { SPDLOG_DEBUG( "Applied {} toxicity", toxicity_delta ); }
  }
  for ( const auto &[name, toxicity_delta] : action.toxidrome().named_values() )
  {
    add_pending_toxidrome( name, toxicity_delta );
  }
}

void PlayerStats::add_pending_toxidrome( std::string_view name, int delta )
{
  if ( delta == 0 ) return;
  auto it = std::ranges::find( m_pending.toxidrome, name, &std::pair<std::string_view, int>::first );
  if ( it == m_pending.toxidrome.end() ) { m_pending.toxidrome.emplace_back( name, delta ); }
  else { it->second += delta; }
}

void PlayerStats::record_toxidrome_change( const std::vector<std::pair<std::string_view, int>> &before )
{
  const auto after = m_toxidrome->named_values();
  const auto value_in = []( const auto &values, std::string_view name )
  {
    const auto it = std::ranges::find( values, name, &std::pair<std::string_view, int>::first );
    return it == values.end() ? 0 : it->second;
  };
  const auto add = [&]( std::string_view name ) { add_pending_toxidrome( name, value_in( after, name ) - value_in( before, name ) ); };
  // a toxidrome can appear (in after only), change, or be cured (in before only)
  for ( const auto &[name, value] : after )
  {
    add( name );
  }
  for ( const auto &[name, value] : before )
  {
    if ( value_in( after, name ) == 0 ) add( name );
  }
}

bool PlayerStats::has_pending() const
{
  return m_pending.health != 0 or m_pending.fear != 0 or m_pending.despair != 0 or m_pending.infamy != 0 or m_pending.luck != 0 or
         std::ranges::any_of( m_pending.toxidrome, []( const auto &entry ) { return entry.second != 0; } );
}

std::vector<std::string> PlayerStats::take_pending_lines()
{
  std::vector<std::string> lines;
  const auto add_line = [&]( std::string_view name, int delta )
  {
    if ( delta != 0 ) lines.push_back( std::format( "{:+} {}", delta, name ) );
  };
  add_line( "health", m_pending.health );
  add_line( "fear", m_pending.fear );
  add_line( "despair", m_pending.despair );
  add_line( "infamy", m_pending.infamy );
  add_line( "luck", m_pending.luck );
  for ( const auto &[name, delta] : m_pending.toxidrome )
  {
    add_line( name, delta );
  }
  clear_pending();
  return lines;
}

void PlayerStats::clear_pending() { m_pending = PendingDeltas{}; }

} // namespace Game::Cmp
