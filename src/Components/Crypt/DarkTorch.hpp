#ifndef SRC_COMPONENTS_CRYPT_DARKTORCH_HPP__
#define SRC_COMPONENTS_CRYPT_DARKTORCH_HPP__

namespace Game::Cmp::Crypt
{

//! @brief Tag on a crypt-scene entity: the lights are out, so the player's torch reaches further by
//! Cmp::Persist::CryptDarkTorchRadiusScale (see Utils::Player::get_torch_light_radius()). Lives in the crypt
//! registry only and is never transferred back to the graveyard (see RegistryTransfer::copy_reg()).
struct DarkTorch
{
};

} // namespace Game::Cmp::Crypt

#endif // SRC_COMPONENTS_CRYPT_DARKTORCH_HPP__
