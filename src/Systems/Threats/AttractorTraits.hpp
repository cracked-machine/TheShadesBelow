#ifndef SRC_SYSTEMS_THREATS_ATTRACTORTRAITS_HPP__
#define SRC_SYSTEMS_THREATS_ATTRACTORTRAITS_HPP__

#include <Components/Crypt/Whirlpool.hpp>
#include <Components/Persistent/GravityWellDiameter.hpp>
#include <Components/Persistent/GravityWellForce.hpp>
#include <Components/Persistent/WhirlpoolWellDiameter.hpp>
#include <Components/Persistent/WhirlpoolWellForce.hpp>
#include <Components/Wormhole/Singularity.hpp>

#include <concepts>
#include <tuple>

namespace Game::Sys
{

//! @brief Traits describing the gravity well of an attractor component type: the persisted settings that size it and set
//! its pull. Specialized per attractor type; see AttractorSystem.
//! @tparam T The attractor component (e.g. Cmp::Wormhole::Singularity, Cmp::Crypt::Whirlpool). Its entity's
//! Cmp::Position is the attractor's footprint, whose centre is the well's centre.
template <typename T>
struct AttractorTraits;

//! @brief Traits for a wormhole's singularity: a fixed-size well.
template <>
struct AttractorTraits<Cmp::Wormhole::Singularity>
{
  //! @brief Persisted well diameter, in grid cells. 0 disables the pull.
  using DiameterType = Cmp::Persist::GravityWellDiameter;
  //! @brief Persisted pull speed, px/s. 0 disables the pull.
  using ForceType = Cmp::Persist::GravityWellForce;
  //! @brief Multiplier applied to DiameterType for this attractor.
  //! @return float Always 1: every singularity has the same well.
  static float size_scale( const Cmp::Wormhole::Singularity & /*unused*/ ) { return 1.f; }
};

//! @brief Traits for a Flooded crypt whirlpool: the well grows with the whirlpool's footprint.
template <>
struct AttractorTraits<Cmp::Crypt::Whirlpool>
{
  //! @brief Persisted well diameter, in grid cells, for a 16px whirlpool. 0 disables the pull.
  using DiameterType = Cmp::Persist::WhirlpoolWellDiameter;
  //! @brief Persisted pull speed, px/s. 0 disables the pull.
  using ForceType = Cmp::Persist::WhirlpoolWellForce;
  //! @brief Width (px) of the whirlpool that DiameterType is given for
  static constexpr float kBaseSizePx = 16.f;
  //! @brief Multiplier applied to DiameterType for this whirlpool.
  //! @return float x1 at 16px, x2 at 32px.
  static float size_scale( const Cmp::Crypt::Whirlpool &whirlpool ) { return whirlpool.size_px / kBaseSizePx; }
};

//! @brief Requirements for an attractor component type: an AttractorTraits<T> specialization naming its persisted
//! diameter and force, and a size_scale() for each instance.
template <typename T>
concept ValidAttractor = requires( const T &attractor ) {
  typename AttractorTraits<T>::DiameterType;
  typename AttractorTraits<T>::ForceType;
  { AttractorTraits<T>::size_scale( attractor ) } -> std::convertible_to<float>;
};

//! @brief Every attractor type, in the order find_attractor_well_containing() checks them. Register a new attractor here.
using AttractorTypes = std::tuple<Cmp::Wormhole::Singularity, Cmp::Crypt::Whirlpool>;

} // namespace Game::Sys

#endif // SRC_SYSTEMS_THREATS_ATTRACTORTRAITS_HPP__
