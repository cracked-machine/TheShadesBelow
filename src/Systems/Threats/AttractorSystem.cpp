#include <Systems/Threats/AttractorSystem.hpp>

#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Utils/Constants.hpp>

#include <entt/entity/registry.hpp>

namespace Game::Sys
{

template <ValidAttractor AttractorType>
float AttractorWellQuery<AttractorType>::well_radius( entt::registry &reg, const AttractorType &attractor )
{
  using Traits = AttractorTraits<AttractorType>;
  const float diameter = Sys::PersistSystem::get<typename Traits::DiameterType>( reg ).get_value();
  if ( diameter <= 0.f ) return 0.f;
  return diameter * 0.5f * Constants::kGridSizePxF.x * Traits::size_scale( attractor );
}

template <ValidAttractor AttractorType>
std::optional<AttractorWell> AttractorWellQuery<AttractorType>::find_well_containing( entt::registry &reg, const Cmp::Position &pos )
{
  using Traits = AttractorTraits<AttractorType>;
  const float force = Sys::PersistSystem::get<typename Traits::ForceType>( reg ).get_value();
  if ( force <= 0.f ) return std::nullopt;

  const sf::Vector2f actor_centre = pos.getCenter();
  for ( auto [attractor_entt, attractor_cmp, attractor_pos_cmp] : reg.view<AttractorType, Cmp::Position>().each() )
  {
    const float radius = well_radius( reg, attractor_cmp );
    if ( radius <= 0.f ) continue;
    const sf::Vector2f centre = attractor_pos_cmp.getCenter();
    if ( ( actor_centre - centre ).lengthSquared() <= radius * radius ) return AttractorWell{ centre, force };
  }
  return std::nullopt;
}

template struct AttractorWellQuery<Cmp::Wormhole::Singularity>;
template struct AttractorWellQuery<Cmp::Crypt::Whirlpool>;

std::optional<AttractorWell> find_attractor_well_containing( entt::registry &reg, const Cmp::Position &pos )
{
  return std::apply(
      [&]<typename... AttractorType>( [[maybe_unused]] const AttractorType &... )
      {
        std::optional<AttractorWell> well;
        // stop at the first type with a well containing `pos`
        ( ( well = well ? well : AttractorWellQuery<AttractorType>::find_well_containing( reg, pos ) ), ... );
        return well;
      },
      AttractorTypes{} );
}

} // namespace Game::Sys
