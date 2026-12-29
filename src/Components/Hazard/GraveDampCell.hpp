#ifndef SRC_COMPONENTS_HAZARD_GRAVEDAMPCELL_HPP__
#define SRC_COMPONENTS_HAZARD_GRAVEDAMPCELL_HPP__

namespace Game::Cmp
{

//! @brief Marks a Cmp::FumeCloud, and each of its Cmp::FumeCell, as GraveDamp: noxious fumes released by an opened grave
//! (Cmp::Grave::Consequence::Type::GRAVE_DAMP). Drawn mustard yellow, see Factory::Shader::add_grave_damp().
struct GraveDampCell
{
};

} // namespace Game::Cmp

#endif // SRC_COMPONENTS_HAZARD_GRAVEDAMPCELL_HPP__
