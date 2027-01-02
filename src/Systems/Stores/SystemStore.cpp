
#include <SceneControl/SceneInputRouter.hpp>
#include <Systems/ActionSystem.hpp>
#include <Systems/AltarSystem.hpp>
#include <Systems/AnimSystem.hpp>
#include <Systems/ArrowSystem.hpp>
#include <Systems/BaseSystem.hpp>
#include <Systems/BurrSystem.hpp>
#include <Systems/CartHorseSystem.hpp>
#include <Systems/CryptSystem.hpp>
#include <Systems/FlyingSystem.hpp>
#include <Systems/FootstepSystem.hpp>
#include <Systems/GraveSystem.hpp>
#include <Systems/HealingSpringSystem.hpp>
#include <Systems/InventorySystem.hpp>
#include <Systems/ItemSystem.hpp>
#include <Systems/LootSystem.hpp>
#include <Systems/ParticleSystem.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PlantSystem.hpp>
#include <Systems/PlayerSystem.hpp>
#include <Systems/ProcGen/CellAutomataSystem.hpp>
#include <Systems/ProcGen/DLASystem.hpp>
#include <Systems/ProcGen/DowsingGuideSystem.hpp>
#include <Systems/ProcGen/LevelGenerator.hpp>
#include <Systems/ProcGen/PassageSystem.hpp>
#include <Systems/ProcGen/UniversityBuildingGenerator.hpp>
#include <Systems/ProcGen/VillageBuildingGenerator.hpp>
#include <Systems/ProcGen/VillagePathwayGenerator.hpp>
#include <Systems/ProcGen/VillagePropGenerator.hpp>
#include <Systems/Render/BarberOverlaySystem.hpp>
#include <Systems/Render/CartOverlaySystem.hpp>
#include <Systems/Render/CompleteGraveyardPromptOverlaySystem.hpp>
#include <Systems/Render/DebugOverlaySystem.hpp>
#include <Systems/Render/GrimoireOverlaySystem.hpp>
#include <Systems/Render/WeaponModOverlaySystem.hpp>
#include <Systems/Render/HudOverlaySystem.hpp>
#include <Systems/Render/LevelCompleteOverlaySystem.hpp>
#include <Systems/Render/OverlayArbitrationSystem.hpp>
#include <Systems/Render/PauseOverlaySystem.hpp>
#include <Systems/Render/QuitGamePromptOverlaySystem.hpp>
#include <Systems/Render/RenderGameSystem.hpp>
#include <Systems/Render/RenderMenuSystem.hpp>
#include <Systems/Render/ShopOverlaySystem.hpp>
#include <Systems/Render/TooltipOverlaySystem.hpp>
#include <Systems/Render/VisibilityMaskRenderSystem.hpp>
#include <Systems/RuinSystem.hpp>
#include <Systems/ShaderSystem.hpp>
#include <Systems/ShopSystem.hpp>
#include <Systems/Stores/ApparatusStore.hpp>
#include <Systems/Stores/ItemStore.hpp>
#include <Systems/Stores/NpcStore.hpp>
#include <Systems/Stores/SpriteStore.hpp>
#include <Systems/Stores/SystemStore.hpp>
#include <Systems/TeleportSystem.hpp>
#include <Systems/Threats/BombSystem.hpp>
#include <Systems/Threats/CorruptionHazardSystem.hpp>
#include <Systems/Threats/DrKnoxSystem.hpp>
#include <Systems/Threats/FumeSystem.hpp>
#include <Systems/Threats/LightningSystem.hpp>
#include <Systems/Threats/NpcSystem.hpp>
#include <Systems/Threats/ShockwaveSystem.hpp>
#include <Systems/Threats/SinkHoleHazardSystem.hpp>
#include <Systems/Threats/WatchmanSystem.hpp>
#include <Systems/Threats/WhirlpoolSystem.hpp>
#include <Systems/Threats/WispSystem.hpp>
#include <Systems/Threats/WormholeSystem.hpp>
#include <Systems/UniversityApparatusSystem.hpp>
#include <Systems/UniversityLeverSystem.hpp>
#include <Systems/UniversityRoomDoorSystem.hpp>
#include <Systems/UniversitySecretPassageSystem.hpp>
#include <Systems/VillageHorseSystem.hpp>
#include <Systems/VillageSignpostSystem.hpp>
#include <Systems/VillageStorageSystem.hpp>

namespace Game::Sys
{

Store::Store(
    sf::RenderWindow &window, Audio::SoundBank &sound_bank, entt::dispatcher &nav_event_dispatcher, entt::dispatcher &scenemanager_event_dispatcher
)
    : m_sprite_store( std::make_unique<SpriteStore>() ),
      m_item_store( std::make_unique<ItemStore>() ),
      m_npc_store( std::make_unique<NpcStore>() ),
      m_apparatus_store( std::make_unique<ApparatusStore>() )
{
  // before ActionSystem: their Events::PlayerActionEvent handlers run in construction order, so a DIG tries plants
  // before obstacles and pots
  emplace<Type::PlantSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::ActionSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::ArrowSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::AltarSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::AnimSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::BombSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::BurrSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::CartHorseSystem>( m_initial_reg, window, sound_bank, scenemanager_event_dispatcher );
  emplace<Type::CellAutomataSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::DiffusionLtdAggrSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::DowsingGuideSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::CorruptionHazardSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::CryptSystem>( m_initial_reg, window, sound_bank, scenemanager_event_dispatcher );
  emplace<Type::FootstepSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::FumeSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::GraveSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::FlyingSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::GrimoireOverlaySystem>( m_initial_reg, window, sound_bank );
  emplace<Type::WeaponModOverlaySystem>( m_initial_reg, window, sound_bank );
  emplace<Type::HealingSpringSystem>( m_initial_reg, window, sound_bank, scenemanager_event_dispatcher );
  emplace<Type::InventorySystem>( m_initial_reg, window, sound_bank );
  emplace<Type::ItemSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::RuinSystem>( m_initial_reg, window, sound_bank, scenemanager_event_dispatcher );
  emplace<Type::LightningSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::LootSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::NpcSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::ParticleSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::PassageSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::CartOverlaySystem>( m_initial_reg, window, sound_bank );
  emplace<Type::PauseOverlaySystem>( m_initial_reg, window, sound_bank );
  emplace<Type::PlayerSystem>( m_initial_reg, window, sound_bank, scenemanager_event_dispatcher );
  emplace<Type::PersistSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::LevelGenerator>( m_initial_reg, window, sound_bank );
  emplace<Type::VillageBuildingGenerator>( m_initial_reg, window, sound_bank );
  emplace<Type::VillagePathwayGenerator>( m_initial_reg, window, sound_bank );
  emplace<Type::VillagePropGenerator>( m_initial_reg, window, sound_bank );
  emplace<Type::UniversityBuildingGenerator>( m_initial_reg, window, sound_bank );
  emplace<Type::DebugOverlaySystem>( m_initial_reg, window, sound_bank, *this );
  emplace<Type::RenderGameSystem>( m_initial_reg, window, sound_bank, *this );
  emplace<Type::VisibilityMaskRenderSystem>( m_initial_reg, window, sound_bank, *this );
  emplace<Type::RenderMenuSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::HudOverlaySystem>( m_initial_reg, window, sound_bank );
  emplace<Type::ShopOverlaySystem>( m_initial_reg, window, sound_bank );
  emplace<Type::BarberOverlaySystem>( m_initial_reg, window, sound_bank, *this );
  emplace<Type::CompleteGraveyardPromptOverlaySystem>( m_initial_reg, window, sound_bank );
  emplace<Type::QuitGamePromptOverlaySystem>( m_initial_reg, window, sound_bank, scenemanager_event_dispatcher );
  emplace<Type::LevelCompleteOverlaySystem>( m_initial_reg, window, sound_bank );
  emplace<Type::OverlayArbitrationSystem>( m_initial_reg, window, sound_bank, *this );
  emplace<Type::ShaderSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::SceneInputRouter>( m_initial_reg, window, sound_bank, nav_event_dispatcher, scenemanager_event_dispatcher );
  emplace<Type::ShockwaveSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::ShopSystem>( m_initial_reg, window, sound_bank, scenemanager_event_dispatcher );
  emplace<Type::SinkHoleHazardSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::TeleportSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::TooltipOverlaySystem>( m_initial_reg, window, sound_bank );
  emplace<Type::WatchmanSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::DrKnoxSystem>( m_initial_reg, window, sound_bank, scenemanager_event_dispatcher );
  emplace<Type::UniversityApparatusSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::UniversityLeverSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::UniversityRoomDoorSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::UniversitySecretPassageSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::VillageSignpostSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::VillageHorseSystem>( m_initial_reg, window, sound_bank, scenemanager_event_dispatcher );
  emplace<Type::VillageStorageSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::WispSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::WormholeSystem>( m_initial_reg, window, sound_bank );
  emplace<Type::WhirlpoolSystem>( m_initial_reg, window, sound_bank );
}

Store::~Store() = default;

} // namespace Game::Sys