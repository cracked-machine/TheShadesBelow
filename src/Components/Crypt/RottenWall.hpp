#ifndef SRC_COMPONENTS_CRYPT_ROTTENWALL_HPP__
#define SRC_COMPONENTS_CRYPT_ROTTENWALL_HPP__

namespace Game::Cmp::Crypt
{

//! @brief Tag on a rotten crypt wall's main obstacle entity (drawn with Sys::CryptSystem::kRottenWallSpriteIdx; its
//! cap shares its Cmp::UUID). Placed by Sys::CryptSystem::add_rotten_walls() in the Flooded crypt; the wall crumbles
//! when the player comes near and releases vermin (see Sys::CryptSystem::crumble_nearby_rotten_walls()). Lives in the
//! crypt registry only and is never transferred back to the graveyard (see RegistryTransfer::copy_reg()).
struct RottenWall
{
};

} // namespace Game::Cmp::Crypt

#endif // SRC_COMPONENTS_CRYPT_ROTTENWALL_HPP__
