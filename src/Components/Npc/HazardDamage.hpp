#ifndef SRC_COMPONENTS_NPC_HAZARDDAMAGE_HPP__
#define SRC_COMPONENTS_NPC_HAZARDDAMAGE_HPP__

namespace Game::Cmp::Npc
{

//! @brief The environmental hazards that can damage an NPC, see "damage_from_hazard" in npc.json.
enum class HazardKind {
  //! @brief Embers from burning plants, Cmp::Particle::EmberParticleSprite.
  PLANT_EMBERS,
  //! @brief Lava fireballs, Cmp::Particle::LavaFireballParticleSprite.
  LAVA_PARTICLE,
  //! @brief Sinkhole cells, Cmp::SinkholeCell. Applied once per cell entered.
  SINKHOLE,
  //! @brief Corruption cells, Cmp::CorruptionCell. Applied once per cell entered.
  CORRUPTION,
  //! @brief GraveDamp cells, Cmp::FumeCell marked Cmp::GraveDampCell. Applied once per cell entered.
  GRAVE_DAMP,
  //! @brief Shards of furniture destroyed by lightning, Cmp::Particle::FurnitureExplosionParticleSprite.
  FURNITURE_SHARDS,
};

//! @brief Health an NPC loses to each hazard, see "damage_from_hazard" in npc.json. Zero means the hazard ignores it.
struct HazardDamage
{
  int plant_embers{ 0 };
  int lava_particle{ 0 };
  int sinkhole{ 0 };
  int corruption{ 0 };
  int grave_damp{ 0 };
  int furniture_shards{ 0 };

  [[nodiscard]] int get( HazardKind kind ) const
  {
    switch ( kind )
    {
      case HazardKind::PLANT_EMBERS:
        return plant_embers;
      case HazardKind::LAVA_PARTICLE:
        return lava_particle;
      case HazardKind::SINKHOLE:
        return sinkhole;
      case HazardKind::CORRUPTION:
        return corruption;
      case HazardKind::GRAVE_DAMP:
        return grave_damp;
      case HazardKind::FURNITURE_SHARDS:
        return furniture_shards;
    }
    return 0;
  }
};

} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_HAZARDDAMAGE_HPP__
