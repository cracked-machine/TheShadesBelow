#ifndef SRC_CMPS_TOXIDROME_TOXIDROMES_HPP__
#define SRC_CMPS_TOXIDROME_TOXIDROMES_HPP__

#include <algorithm>
#include <entt/core/type_info.hpp>
#include <entt/fwd.hpp>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Game::Cmp::Toxicity
{

//! @brief Holds the set of toxidrome effects currently active on an entity, each with
//! the toxicity value it contributes while active.

class Toxidrome
{
public:
  template <typename T>
  [[nodiscard]] bool has() const
  {
    return m_active.contains( entt::type_hash<T>::value() );
  }

  //! @brief Applies the given toxicity delta to T. See apply( entt::id_type, int ).
  //! @tparam T
  //! @param toxicity_delta
  //! @return true
  //! @return false
  template <typename T>
  bool apply( int toxicity_delta )
  {
    return apply( entt::type_hash<T>::value(), toxicity_delta );
  }

  //! @brief Runtime-id counterpart of apply<T>(), for merging in a set of toxidrome
  //! deltas whose concrete types aren't known until iteration (e.g. applying an
  //! action's Toxidrome element by element).
  //!
  //! A positive delta adds T, or accumulates onto its existing toxicity contribution
  //! if already active (e.g. repeated venom exposure keeps raising the venom meter),
  //! capped at 100 to match every other player stat. If T is excluded by an
  //! already-active toxidrome, the delta is instead spent fighting the excluding
  //! toxidrome(s) down towards zero (e.g. repeated tachycardia exposure wears down an
  //! active bradycardia). Once they're driven to zero and removed, the clash resolves
  //! and T takes over completely with whatever delta remains; while any excluding
  //! toxidrome is still active, T stays out and this returns false.
  //!
  //! A negative delta only reduces an already-active T (e.g. a cure), removing it once
  //! it reaches zero. It returns false if T isn't active. A zero delta is a no op.
  //! @param id
  //! @param toxicity_delta
  //! @return true if the toxidrome set changed
  //! @return false
  bool apply( entt::id_type id, int toxicity_delta );

  //! @brief Stores T's toxicity verbatim, with no clamping or exclusion checks.
  //! @details For building an action's signed toxicity deltas (see Factory::Toxicity::ToxidromeBuilder,
  //! which checks exclusions at compile time), not for changing an entity's live toxidromes.
  //! @tparam T
  //! @param toxicity
  template <typename T>
  void set( int toxicity )
  {
    m_active.insert_or_assign( entt::type_hash<T>::value(), toxicity );
  }

  //! @brief Remove the toxidrome effect from the list
  //! @tparam T
  template <typename T>
  void remove()
  {
    m_active.erase( entt::type_hash<T>::value() );
  }

  //! @brief Reduces every active toxidrome's own toxicity contribution by up to `amount`
  //!        (e.g. from healing over time), removing any that reach zero. Returns the total
  //!        actually removed, summed across all active toxidromes.
  //! @param amount
  //! @return int
  int decay_all( int amount );

  //! @brief The non-zero toxidromes by name ("tachycardia", "bradycardia", "hallucinogen", "hypoxia", "phototoxia", "venom",
  //! "vertigo", in that order), each with its toxicity value, e.g. to list an action's toxidrome deltas.
  //! @return std::vector<std::pair<std::string_view, int>>
  [[nodiscard]] std::vector<std::pair<std::string_view, int>> named_values() const;

  [[nodiscard]] auto begin() const { return m_active.begin(); }
  [[nodiscard]] auto end() const { return m_active.end(); }

  //! @brief Look up the toxicity level for the toxidrome T
  //! @tparam T The toxidrome type to look up
  //! @return std::optional<int>
  template <typename T>
  [[nodiscard]] std::optional<int> at() const
  {
    const auto it = m_active.find( entt::type_hash<T>::value() );
    if ( it == m_active.end() ) return std::nullopt;
    return it->second;
  }

private:
  //! @brief True if any currently active toxidrome excludes Ex.
  //! @tparam Ex
  template <typename... Ex>
  [[nodiscard]] bool excludes_active( entt::exclude_t<Ex...> /*unused*/ ) const;

  //! @brief Checks id against every known toxidrome tag type Ts, given explicitly by
  //! is_excluded() below, and tests the matching type's own excludes against m_active.
  //! @tparam Ts
  //! @param id
  //! @return true
  //! @return false
  template <typename... Ts>
  [[nodiscard]] bool is_excluded_by( entt::id_type id ) const;

  //! @brief Checks if the given toxidrome type id is excluded by an already-active toxidrome.
  //! @param id The hashed type id to check
  //! @return true
  //! @return false
  [[nodiscard]] bool is_excluded( entt::id_type id ) const;

  //! @brief Spends up to `delta` reducing T's own active toxicity value towards zero,
  //! removing T once it reaches zero. Returns whatever of `delta` wasn't needed for that
  //! (0 if T is still active afterwards, or wasn't active at all).
  //! @tparam T
  //! @param delta
  //! @return int
  template <typename T>
  int fight_one( int delta );

  //! @brief Spends `delta` fighting down every active toxidrome in Ex, in order, carrying
  //! any leftover from one on to the next.
  //! @tparam Ex
  //! @param delta
  //! @return int
  template <typename... Ex>
  int fight_active( entt::exclude_t<Ex...> /*unused*/, int delta );

  //! @brief Finds the known toxidrome type Ts matching id and fights down whichever active
  //! toxidromes it excludes, given explicitly by fight_exclusion() below.
  //! @tparam Ts
  //! @param id
  //! @param delta
  //! @return int
  template <typename... Ts>
  int fight_exclusion_by( entt::id_type id, int delta );

  //! @brief Spends `delta` fighting down whichever already-active toxidromes exclude id,
  //! removing any that are driven to zero. Returns whatever of `delta` is left over once
  //! they're all gone (0 if any excluding toxidrome is still active).
  //! @param id
  //! @param delta
  //! @return int
  int fight_exclusion( entt::id_type id, int delta );

  // id -> the toxicity value it contributes while active.
  std::unordered_map<entt::id_type, int> m_active;
};

} // namespace Game::Cmp::Toxicity

#endif // SRC_CMPS_TOXIDROME_TOXIDROMES_HPP__
