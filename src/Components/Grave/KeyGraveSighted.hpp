#ifndef SRC_CMPS_GRAVE_KEYGRAVESIGHTED_HPP__
#define SRC_CMPS_GRAVE_KEYGRAVESIGHTED_HPP__

namespace Game::Cmp::Grave
{

//! @brief Tags a Cmp::Grave::KeyGrave that has come into view and had its crow sent (see Events::CrowGuideEvent), so
//! each key grave summons its crow only once.
struct KeyGraveSighted
{
};

} // namespace Game::Cmp::Grave

#endif // SRC_CMPS_GRAVE_KEYGRAVESIGHTED_HPP__
