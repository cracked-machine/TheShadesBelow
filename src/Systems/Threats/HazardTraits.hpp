#ifndef SRC_SYSTEMS_THREATS_HAZARDTRAITS_HPP__
#define SRC_SYSTEMS_THREATS_HAZARDTRAITS_HPP__

#include <Components/Hazard/CorruptionCell.hpp>
#include <Components/Hazard/Field.hpp>
#include <Components/Hazard/SinkholeCell.hpp>
#include <Components/Npc/HazardDamage.hpp>
#include <Components/Persistent/CorruptionSeed.hpp>
#include <Components/Persistent/CorruptionSpreadPeriod.hpp>
#include <Components/Persistent/CryptCorruptionSpreadPeriod.hpp>
#include <Components/Persistent/CryptSinkholeSpreadPeriod.hpp>
#include <Components/Persistent/SinkholeSeed.hpp>
#include <Components/Persistent/SinkholeSpreadPeriod.hpp>
#include <Components/Player/Mortality.hpp>

namespace Game::Sys
{

//! @brief Traits describing how a HazardFieldSystem should behave for a given hazard cell component type. Specialized per hazard type.
//! @tparam T The hazard cell component type (e.g. Cmp::SinkholeCell, Cmp::CorruptionCell) this specialization describes.
template <typename T>
struct HazardTraits;

//! @brief Traits for Sinkhole hazard field types: kills instantly on contact and excludes corruption cells.
template <>
struct HazardTraits<Cmp::SinkholeCell>
{
  //! @brief Persisted RNG seed component used to pick this hazard's initial spawn position.
  using SeedType = Cmp::Persist::SinkholeSeed;
  //! @brief Tag component on each sinkhole field entity.
  using FieldType = Cmp::Hazard::SinkholeField;
  //! @brief Persisted seconds between spread ticks.
  using SpreadPeriodType = Cmp::Persist::SinkholeSpreadPeriod;
  //! @brief Persisted seconds between spread ticks in the crypt.
  using CryptSpreadPeriodType = Cmp::Persist::CryptSinkholeSpreadPeriod;
  //! @brief Hazard component type that must not already be present on a cell for it to become a sinkhole.
  using ExcludeHazard = Cmp::CorruptionCell;
  //! @brief Whether contact with this hazard kills the player/NPC outright rather than applying gradual damage.
  static constexpr bool kills_instantly = true;
  //! @brief Cmp::Player::Mortality::State to transition the player into on contact.
  static constexpr Cmp::Player::Mortality::State mortality_state = Cmp::Player::Mortality::State::FALLING;
  //! @brief Which entry of an NPC's "damage_from_hazard" (npc.json) this hazard deals, once per cell entered.
  static constexpr Cmp::Npc::HazardKind kHazardKind = Cmp::Npc::HazardKind::SINKHOLE;
  //! @brief AnimData sprite type identifier used when spawning a sinkhole cell.
  static constexpr std::string_view sprite_type = "sprite.graveyard.hazard.sinkhole";
  //! @brief Each eligible adjacent cell is converted with a 1-in-(odds + 1) chance per spread tick.
  static constexpr int odds = 2;
  //! @brief Whether the field spreads into open floor as well as obstacles. Reserved positions (multiblocks, walls,
  //! exit, spawn area, world items) and loot/NPC containers are always off limits.
  static constexpr bool spreads_to_open_floor = true;
};

//! @brief Traits for Corruption hazard field types: gradually drains health on contact and excludes sinkhole cells.
template <>
struct HazardTraits<Cmp::CorruptionCell>
{
  //! @brief Persisted RNG seed component used to pick this hazard's initial spawn position.
  using SeedType = Cmp::Persist::CorruptionSeed;
  //! @brief Tag component on each corruption field entity.
  using FieldType = Cmp::Hazard::CorruptionField;
  //! @brief Persisted seconds between spread ticks.
  using SpreadPeriodType = Cmp::Persist::CorruptionSpreadPeriod;
  //! @brief Persisted seconds between spread ticks in the crypt.
  using CryptSpreadPeriodType = Cmp::Persist::CryptCorruptionSpreadPeriod;
  //! @brief Hazard component type that must not already be present on a cell for it to become corrupted.
  using ExcludeHazard = Cmp::SinkholeCell;
  //! @brief Whether contact with this hazard kills the player/NPC outright rather than applying gradual damage.
  static constexpr bool kills_instantly = false;
  //! @brief Cmp::Player::Mortality::State to transition the player into once health has been drained to zero.
  static constexpr Cmp::Player::Mortality::State mortality_state = Cmp::Player::Mortality::State::DECAYING;
  //! @brief Which entry of an NPC's "damage_from_hazard" (npc.json) this hazard deals, once per cell entered.
  static constexpr Cmp::Npc::HazardKind kHazardKind = Cmp::Npc::HazardKind::CORRUPTION;
  //! @brief AnimData sprite type identifier used when spawning a corruption cell.
  static constexpr std::string_view sprite_type = "sprite.graveyard.hazard.corruption";
  //! @brief Each eligible adjacent obstacle is converted with a 1-in-(odds + 1) chance per spread tick.
  static constexpr int odds = 2;
  //! @brief Whether the field spreads into open floor as well as obstacles.
  static constexpr bool spreads_to_open_floor = true;
};

} // namespace Game::Sys

#endif // SRC_SYSTEMS_THREATS_HAZARDTRAITS_HPP__
