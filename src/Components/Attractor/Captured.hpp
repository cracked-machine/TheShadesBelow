#ifndef SRC_COMPONENTS_ATTRACTOR_CAPTURED_HPP__
#define SRC_COMPONENTS_ATTRACTOR_CAPTURED_HPP__

namespace Game::Cmp::Attractor
{

//! @brief Tag on an actor overlapping the footprint of an attractor of type `T` (e.g. Cmp::Wormhole::Singularity,
//! Cmp::Crypt::Whirlpool). Added and removed by Sys::AttractorSystem::update_captures(), which uses it to tell when an
//! actor enters and leaves. Never transferred between registries.
//! @tparam T The attractor component type.
template <typename T>
struct Captured
{
};

} // namespace Game::Cmp::Attractor

#endif // SRC_COMPONENTS_ATTRACTOR_CAPTURED_HPP__
