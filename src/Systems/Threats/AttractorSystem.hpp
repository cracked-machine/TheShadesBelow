#ifndef SRC_SYSTEMS_THREATS_ATTRACTORSYSTEM_HPP__
#define SRC_SYSTEMS_THREATS_ATTRACTORSYSTEM_HPP__

#include <Components/Attractor/Captured.hpp>
#include <Components/Direction.hpp>
#include <Components/Player/Flying.hpp>
#include <Components/Position.hpp>
#include <Systems/BaseSystem.hpp>
#include <Systems/Threats/AttractorTraits.hpp>

#include <SFML/System/Vector2.hpp>
#include <entt/entity/registry.hpp>

#include <optional>
#include <utility>
#include <vector>

//! @brief Attractors are features that pull the player and NPCs towards their centre: a wormhole's singularity
//! (Cmp::Wormhole::Singularity) or a Flooded crypt whirlpool (Cmp::Crypt::Whirlpool). They share a gravity well, sized and
//! powered by their AttractorTraits, and differ only in what happens to an actor that they capture.
//! The pull itself is applied by Sys::PlayerSystem::update_gravity_well_pull() and Sys::NpcSystem::update_gravity_well_pull(),
//! through find_attractor_well_containing().

namespace Game::Sys
{

//! @brief A circle that pulls the player and NPCs towards its centre.
struct AttractorWell
{
  //! @brief World position (px) actors are pulled towards
  sf::Vector2f centre;
  //! @brief Pull speed, px/s
  float force{ 0.f };
};

//! @brief The gravity well queries for one attractor type. Depends only on AttractorTraits<AttractorType>, so
//! find_attractor_well_containing() and the placement code can use it without the concrete system.
//! @tparam AttractorType The attractor component type.
template <ValidAttractor AttractorType>
struct AttractorWellQuery
{
  //! @brief Radius (px) of an attractor's pull: AttractorTraits::DiameterType grid cells, scaled by
  //! AttractorTraits::size_scale().
  //! @param reg
  //! @param attractor The attractor component.
  //! @return float The radius in pixels; 0 if the pull is disabled.
  static float well_radius( entt::registry &reg, const AttractorType &attractor );

  //! @brief The well of this type whose circle contains the centre of `pos`.
  //! @param reg
  //! @param pos The actor's bounds.
  //! @return std::optional<AttractorWell> std::nullopt if `pos` is in no well; a well with a zero diameter or force never pulls.
  static std::optional<AttractorWell> find_well_containing( entt::registry &reg, const Cmp::Position &pos );
};

//! @brief The well of any attractor type (see AttractorTypes, checked in order) whose circle contains the centre of `pos`.
//! @param reg
//! @param pos The actor's bounds.
//! @return std::optional<AttractorWell> std::nullopt if `pos` is in no well.
std::optional<AttractorWell> find_attractor_well_containing( entt::registry &reg, const Cmp::Position &pos );

//! @brief Base for the attractor systems (WormholeSystem, WhirlpoolSystem). Shared mechanics live here: the gravity
//! well queries and capture tracking. What happens to a captured actor lives in the concrete system as hooks, each
//! optional (the no-op defaults below are used when a system doesn't declare its own):
//! - `void on_captured( entt::entity actor, entt::entity attractor )`: the actor has just entered the attractor's footprint.
//! - `void while_captured( entt::entity actor, entt::entity attractor )`: the actor is in the footprint; called every
//!   update_captures(), including the one that captured it, after on_captured().
//! - `void on_released( entt::entity actor )`: the actor has left the footprint.
//! The hooks are dispatched statically through update_captures()'s explicit object parameter (deducing this), so no
//! virtuals or CRTP are needed. Concrete systems declare this base a friend so it can reach private hooks.
//! @tparam AttractorType The attractor component type. Must satisfy the ValidAttractor concept.
template <ValidAttractor AttractorType>
class AttractorSystem : public Sys::BaseSystem
{
public:
  //! @brief The gravity well queries for this system's attractor type.
  using Query = AttractorWellQuery<AttractorType>;

  //! @brief Construct a new Attractor System object
  //! @param reg
  //! @param window
  //! @param sound_bank
  AttractorSystem( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
      : Sys::BaseSystem( reg, window, sound_bank )
  {
  }

protected:
  //! @brief Track which actors (entities with Cmp::Direction and Cmp::Position) overlap an attractor's footprint, tagging
  //! them with Cmp::Attractor::Captured, and call the concrete system's hooks as they enter, stay and leave. A flying player hovers
  //! over the attractor: it is never captured, but one already captured stays so until it leaves the footprint.
  //! @param self The concrete system, deduced from the call; its hooks hide the defaults below.
  void update_captures( this auto &self )
  {
    using CapturedTag = Cmp::Attractor::Captured<AttractorType>;
    auto &reg = self.reg();
    auto attractor_view = reg.template view<AttractorType, Cmp::Position>();

    // collect first: the hooks may add and remove components on the actors
    std::vector<std::pair<entt::entity, entt::entity>> held_list;
    std::vector<entt::entity> released_list;
    for ( auto [actor_entt, dir_cmp, pos_cmp] : reg.template view<Cmp::Direction, Cmp::Position>().each() )
    {
      entt::entity attractor_entt = entt::null;
      for ( auto [entt, attractor_cmp, attractor_pos_cmp] : attractor_view.each() )
      {
        if ( pos_cmp.findIntersection( attractor_pos_cmp ) )
        {
          attractor_entt = entt;
          break;
        }
      }

      if ( attractor_entt == entt::null )
      {
        if ( reg.template all_of<CapturedTag>( actor_entt ) ) released_list.push_back( actor_entt );
        continue;
      }
      if ( reg.template all_of<Cmp::Player::Flying>( actor_entt ) ) continue;
      held_list.emplace_back( actor_entt, attractor_entt );
    }

    for ( auto actor_entt : released_list )
    {
      reg.template remove<CapturedTag>( actor_entt );
      self.on_released( actor_entt );
    }
    for ( auto [actor_entt, attractor_entt] : held_list )
    {
      if ( not reg.template all_of<CapturedTag>( actor_entt ) )
      {
        reg.template emplace<CapturedTag>( actor_entt );
        self.on_captured( actor_entt, attractor_entt );
      }
      self.while_captured( actor_entt, attractor_entt );
    }
  }

  //! @brief Default hook: nothing to do when an actor is captured.
  void on_captured( [[maybe_unused]] entt::entity actor, [[maybe_unused]] entt::entity attractor ) {}

  //! @brief Default hook: nothing to do while an actor is held.
  void while_captured( [[maybe_unused]] entt::entity actor, [[maybe_unused]] entt::entity attractor ) {}

  //! @brief Default hook: nothing to do when an actor is released.
  void on_released( [[maybe_unused]] entt::entity actor ) {}
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_THREATS_ATTRACTORSYSTEM_HPP__
