#include <Components/Toxicity/Bradycadia.hpp>
#include <Components/Toxicity/Halucinogen.hpp>
#include <Components/Toxicity/Hypoxia.hpp>
#include <Components/Toxicity/Phototoxia.hpp>
#include <Components/Toxicity/Tachycardia.hpp>
#include <Components/Toxicity/Toxidrome.hpp>
#include <Components/Toxicity/Venom.hpp>
#include <Components/Toxicity/Vertigo.hpp>

namespace Game::Cmp::Toxicity
{

bool Toxidrome::apply( entt::id_type id, int toxicity_delta )
{
  if ( toxicity_delta == 0 ) return false;

  // negative: only reduces an already active toxidrome, removing it at zero
  if ( toxicity_delta < 0 )
  {
    auto it = m_active.find( id );
    if ( it == m_active.end() ) return false;
    it->second += toxicity_delta;
    if ( it->second <= 0 ) m_active.erase( it );
    return true;
  }

  // positive: fight down any excluding toxidromes first
  if ( is_excluded( id ) )
  {
    toxicity_delta = fight_exclusion( id, toxicity_delta );
    if ( is_excluded( id ) ) return false;
  }
  auto it = m_active.find( id );
  if ( it == m_active.end() )
    m_active.emplace( id, std::min( toxicity_delta, 100 ) );
  else
    it->second = std::min( it->second + toxicity_delta, 100 );
  return true;
}

std::vector<std::pair<std::string_view, int>> Toxidrome::named_values() const
{
  const std::pair<std::string_view, std::optional<int>> all[] = { { "tachycardia", at<Tachycardia>() }, { "bradycardia", at<Bradycardia>() },
                                                                  { "hallucinogen", at<Hallucinogen>() }, { "hypoxia", at<Hypoxia>() },
                                                                  { "phototoxia", at<Phototoxia>() },     { "venom", at<Venom>() },
                                                                  { "vertigo", at<Vertigo>() } };
  std::vector<std::pair<std::string_view, int>> values;
  for ( const auto &[name, value] : all )
  {
    if ( value.value_or( 0 ) != 0 ) values.emplace_back( name, *value );
  }
  return values;
}

int Toxidrome::decay_all( int amount )
{
  int total_removed = 0;
  for ( auto it = m_active.begin(); it != m_active.end(); )
  {
    const int removed = std::min( amount, it->second );
    it->second -= removed;
    total_removed += removed;
    if ( it->second <= 0 )
      it = m_active.erase( it );
    else
      ++it;
  }
  return total_removed;
}

template <typename... Ex>
[[nodiscard]] bool Toxidrome::excludes_active( entt::exclude_t<Ex...> /*unused*/ ) const
{
  return ( m_active.contains( entt::type_hash<Ex>::value() ) || ... );
}

template <typename... Ts>
[[nodiscard]] bool Toxidrome::is_excluded_by( entt::id_type id ) const
{
  return ( ( entt::type_hash<Ts>::value() == id && excludes_active( excluded_by<Ts> ) ) || ... );
}

[[nodiscard]] bool Toxidrome::is_excluded( entt::id_type id ) const
{
  return is_excluded_by<Bradycardia, Tachycardia, Hypoxia, Hallucinogen, Phototoxia, Venom, Vertigo>( id );
}

//! @brief Spends up to `delta` reducing T's own active toxicity value towards zero,
//! removing T once it reaches zero. Returns whatever of `delta` wasn't needed for that
//! (0 if T is still active afterwards, or wasn't active at all).
//! @tparam T
//! @param delta
//! @return int
template <typename T>
int Toxidrome::fight_one( int delta )
{
  const auto it = m_active.find( entt::type_hash<T>::value() );
  if ( it == m_active.end() ) return 0;
  const int damage = std::min( delta, it->second );
  it->second -= damage;
  if ( it->second <= 0 ) m_active.erase( it );
  return delta - damage;
}

//! @brief Spends `delta` fighting down every active toxidrome in Ex, in order, carrying
//! any leftover from one on to the next.
//! @tparam Ex
//! @param delta
//! @return int
template <typename... Ex>
int Toxidrome::fight_active( entt::exclude_t<Ex...> /*unused*/, int delta )
{
  ( ( delta = fight_one<Ex>( delta ) ), ... );
  return delta;
}

//! @brief Finds the known toxidrome type Ts matching id and fights down whichever active
//! toxidromes it excludes, given explicitly by fight_exclusion() below.
//! @tparam Ts
//! @param id
//! @param delta
//! @return int
template <typename... Ts>
int Toxidrome::fight_exclusion_by( entt::id_type id, int delta )
{
  ( ( entt::type_hash<Ts>::value() == id ? delta = fight_active( excluded_by<Ts>, delta ) : 0 ), ... );
  return delta;
}

int Toxidrome::fight_exclusion( entt::id_type id, int delta )
{
  return fight_exclusion_by<Bradycardia, Tachycardia, Hypoxia, Hallucinogen, Phototoxia, Venom, Vertigo>( id, delta );
}

} // namespace Game::Cmp::Toxicity