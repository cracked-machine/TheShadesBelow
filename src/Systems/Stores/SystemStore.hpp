#ifndef SRC_SYSTEMS_STORES_SYSTEMSTORE_HPP__
#define SRC_SYSTEMS_STORES_SYSTEMSTORE_HPP__

#include <Systems/CartHorseSystem.hpp>
#include <entt/fwd.hpp>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>

// Forward declarations only
// clang-format off
namespace Game::Audio { class SoundBank; }
namespace sf { class RenderWindow; }
namespace Game::Sys::ProcGen { class CellAutomataSystem; class DLASystem; class DowsingGuideSystem; class LevelGenerator; class UniversityBuildingGenerator; class VillageBuildingGenerator; class VillagePathwayGenerator; class VillagePropGenerator; }
// clang-format on

namespace Game::Sys
{

// Forward declare all system classes
class AnimSystem;
class ActionSystem;
class ArrowSystem;
class AltarSystem;
class BaseSystem;
class BombSystem;
class BurrSystem;
class CartHorseSystem;
class CartOverlaySystem;
class CorruptionHazardSystem;
class CryptSystem;
class FootstepSystem;
class FumeSystem;
class GraveSystem;
class FlyingSystem;
class GrimoireOverlaySystem;
class HealingSpringSystem;
class InventorySystem;
class ItemStore;
class ItemSystem;
class CompleteGraveyardPromptOverlaySystem;
class QuitGamePromptOverlaySystem;
class LevelCompleteOverlaySystem;
class LightningSystem;
class LootSystem;
class PauseOverlaySystem;
class NpcStore;
class NpcSystem;
class ParticleSystem;
class PassageSystem;
class PersistSystem;
class PlantSystem;
class PlayerSystem;
class DebugOverlaySystem;
class RenderGameSystem;
class RenderMenuSystem;
class VisibilityMaskRenderSystem;
class WeaponModOverlaySystem;
class HudOverlaySystem;
class OverlayArbitrationSystem;
class ShopOverlaySystem;
class BarberOverlaySystem;
class RuinSystem;
class SceneInputRouter;
class SinkHoleHazardSystem;
class SpriteStore;
class ShaderSystem;
class ShockwaveSystem;
class ShopSystem;
class TeleportSystem;
class TooltipOverlaySystem;
class DrKnoxSystem;
class UniversityApparatusSystem;
class ApparatusStore;
class UniversityLeverSystem;
class UniversityRoomDoorSystem;
class UniversitySecretPassageSystem;
class VillageSignpostSystem;
class VillageHorseSystem;
class VillageStorageSystem;
class WatchmanSystem;
class WispSystem;
class WormholeSystem;
class WhirlpoolSystem;

//! @brief Owns and type-erases all Sys::* system instances, keyed by Store::Type, so the rest of the codebase can
//! look them up by enum without depending on every system's header.
class Store
{
public:
  //! @brief Key for the SystemStore concrete classes
  enum class Type {
    //! @brief Key for AnimSystem.
    AnimSystem,
    //! @brief Key for AltarSystem.
    AltarSystem,
    //! @brief Key for ArrowSystem.
    ArrowSystem,
    //! @brief Key for BombSystem.
    BombSystem,
    //! @brief Key for BurrSystem.
    BurrSystem,
    //! @brief Key for ProcGen::CartHorseSystem.
    CartHorseSystem,
    //! @brief Key for CartOverlaySystem.
    CartOverlaySystem,
    //! @brief Key for ProcGen::CellAutomataSystem.
    CellAutomataSystem,
    //! @brief Key for CorruptionHazardSystem.
    CorruptionHazardSystem,
    //! @brief Key for CryptSystem.
    CryptSystem,
    //! @brief Key for ProcGen::DLASystem.
    DiffusionLtdAggrSystem,
    //! @brief Key for ProcGen::DowsingGuideSystem.
    DowsingGuideSystem,
    //! @brief Key for ActionSystem.
    ActionSystem,
    //! @brief Key for FootstepSystem.
    FootstepSystem,
    //! @brief Key for FumeSystem.
    FumeSystem,
    //! @brief Key for GraveSystem.
    GraveSystem,
    //! @brief Key for FlyingSystem.
    FlyingSystem,
    //! @brief Key for GrimoireOverlaySystem.
    GrimoireOverlaySystem,
    //! @brief Key for WeaponModOverlaySystem.
    WeaponModOverlaySystem,
    //! @brief Key for HealingSpringSystem.
    HealingSpringSystem,
    //! @brief Key for InventorySystem.
    InventorySystem,
    //! @brief Key for ItemSystem.
    ItemSystem,
    //! @brief Key for RuinSystem.
    RuinSystem,
    //! @brief Key for CompleteGraveyardPromptOverlaySystem.
    CompleteGraveyardPromptOverlaySystem,
    //! @brief Key for QuitGamePromptOverlaySystem.
    QuitGamePromptOverlaySystem,
    //! @brief Key for LevelCompleteOverlaySystem.
    LevelCompleteOverlaySystem,
    //! @brief Key for LightningSystem.
    LightningSystem,
    //! @brief Key for LootSystem.
    LootSystem,
    //! @brief Key for NpcSystem.
    NpcSystem,
    //! @brief Key for ParticleSystem.
    ParticleSystem,
    //! @brief Key for PauseOverlaySystem.
    PauseOverlaySystem,
    //! @brief Key for PassageSystem.
    PassageSystem,
    //! @brief Key for PersistSystem.
    PersistSystem,
    //! @brief Key for PlantSystem.
    PlantSystem,
    //! @brief Key for PlayerSystem.
    PlayerSystem,
    //! @brief Key for ProcGen::LevelGenerator.
    LevelGenerator,
    //! @brief Key for ProcGen::VillageBuildingGenerator.
    VillageBuildingGenerator,
    //! @brief Key for ProcGen::VillagePathwayGenerator.
    VillagePathwayGenerator,
    //! @brief Key for ProcGen::VillagePropGenerator.
    VillagePropGenerator,
    //! @brief Key for ProcGen::UniversityBuildingGenerator.
    UniversityBuildingGenerator,
    //! @brief Key for DebugOverlaySystem.
    DebugOverlaySystem,
    //! @brief Key for RenderGameSystem.
    RenderGameSystem,
    //! @brief Key for RenderMenuSystem.
    RenderMenuSystem,
    //! @brief Key for VisibilityMaskRenderSystem.
    VisibilityMaskRenderSystem,
    //! @brief Key for HudOverlaySystem.
    HudOverlaySystem,
    //! @brief Key for ShopOverlaySystem.
    ShopOverlaySystem,
    //! @brief Key for BarberOverlaySystem.
    BarberOverlaySystem,
    //! @brief Key for OverlayArbitrationSystem.
    OverlayArbitrationSystem,
    //! @brief Key for SceneInputRouter.
    SceneInputRouter,
    //! @brief Key for ShaderSystem.
    ShaderSystem,
    //! @brief Key for ShockwaveSystem.
    ShockwaveSystem,
    //! @brief Key for ShopSystem.
    ShopSystem,
    //! @brief Key for SinkHoleHazardSystem.
    SinkHoleHazardSystem,
    //! @brief Key for WatchmanSystem.
    WatchmanSystem,
    //! @brief Key for DrKnoxSystem.
    DrKnoxSystem,
    //! @brief Key for UniversityApparatusSystem.
    UniversityApparatusSystem,
    //! @brief Key for UniversityLeverSystem.
    UniversityLeverSystem,
    //! @brief Key for UniversityRoomDoorSystem.
    UniversityRoomDoorSystem,
    //! @brief Key for UniversitySecretPassageSystem.
    UniversitySecretPassageSystem,
    //! @brief Key for VillageSignpostSystem.
    VillageSignpostSystem,
    //! @brief Key for VillageHorseSystem.
    VillageHorseSystem,
    //! @brief Key for VillageStorageSystem.
    VillageStorageSystem,
    //! @brief Key for TeleportSystem.
    TeleportSystem,
    //! @brief Key for TooltipOverlaySystem.
    TooltipOverlaySystem,
    //! @brief Key for WispSystem.
    WispSystem,
    //! @brief Key for WormholeSystem.
    WormholeSystem,
    //! @brief Key for WhirlpoolSystem.
    WhirlpoolSystem,
  };

  //! @brief System type traits - Maps each Sys::Store::Type enum value to its concrete class.
  //! @tparam T
  template <Type T>
  struct SystemTraits;

  //! @brief Construct a new Store object
  //! @param window
  //! @param sound_bank
  //! @param nav_event_dispatcher
  //! @param scenemanager_event_dispatcher
  Store( sf::RenderWindow &window, Audio::SoundBank &sound_bank, entt::dispatcher &nav_event_dispatcher,
         entt::dispatcher &scenemanager_event_dispatcher );

  //! @brief Destroy the Store object. Defined out of line so the data store types can stay forward declared here.
  ~Store();

  //! @brief Find the concrete class using the Sys::Store::Type enum
  //! @tparam T
  //! @return auto&
  template <Type T>
  auto &find()
  {
    using SystemType = typename SystemTraits<T>::type;

    auto it = m_sysmap.find( T );
    if ( it == m_sysmap.end() ) { throw std::runtime_error( "System not found in store: " + std::to_string( static_cast<int>( T ) ) ); }
    if ( !it->second ) { throw std::runtime_error( "System pointer is null: " + std::to_string( static_cast<int>( T ) ) ); }

    return static_cast<SystemType &>( *it->second );
  }

  //! @brief Get the first element of the SystemStore
  //! @return Iterator to the first element.
  auto begin() { return m_sysmap.begin(); }

  //! @brief Get the last element of the SystemStore
  //! @return Iterator past the last element.
  auto end() { return m_sysmap.end(); }

  //! @brief Get the size of the SystemStore
  //! @return The number of systems in the store.
  [[nodiscard]] auto size() const { return m_sysmap.size(); }

private:
  //! @brief Data stores, loaded once at startup. Declared before m_sysmap so they are constructed before, and
  //! outlive, all systems.
  std::unique_ptr<SpriteStore> m_sprite_store;
  std::unique_ptr<ItemStore> m_item_store;
  std::unique_ptr<NpcStore> m_npc_store;
  std::unique_ptr<ApparatusStore> m_apparatus_store;

  //! @brief The SystemStore container keyed by Type enum
  std::map<Type, std::unique_ptr<BaseSystem>> m_sysmap;

  //! @brief Empty registry for initialization
  entt::registry m_initial_reg;

  //! @brief Wrapper function that ensures matching pairs are emplaced into SystemStore.
  //! @tparam T
  //! @tparam Args
  //! @param args
  template <Type T, typename... Args>
  void emplace( Args &&...args )
  {
    using SystemType = typename SystemTraits<T>::type;
    m_sysmap.emplace( T, std::make_unique<SystemType>( std::forward<Args>( args )... ) );
  }
};

// Explicit template specializations for SystemTraits
// clang-format off
template<> struct Store::SystemTraits<Store::Type::ActionSystem>             { using type = ActionSystem; };
template<> struct Store::SystemTraits<Store::Type::AltarSystem>              { using type = AltarSystem; };
template<> struct Store::SystemTraits<Store::Type::AnimSystem>               { using type = AnimSystem; };
template<> struct Store::SystemTraits<Store::Type::ArrowSystem>              { using type = ArrowSystem; };
template<> struct Store::SystemTraits<Store::Type::BombSystem>               { using type = BombSystem; };
template<> struct Store::SystemTraits<Store::Type::BurrSystem>               { using type = BurrSystem; };
template<> struct Store::SystemTraits<Store::Type::CartHorseSystem>          { using type = CartHorseSystem; };
template<> struct Store::SystemTraits<Store::Type::CartOverlaySystem>        { using type = CartOverlaySystem; };
template<> struct Store::SystemTraits<Store::Type::CellAutomataSystem>       { using type = ProcGen::CellAutomataSystem; };
template<> struct Store::SystemTraits<Store::Type::CorruptionHazardSystem>   { using type = CorruptionHazardSystem; };
template<> struct Store::SystemTraits<Store::Type::CryptSystem>              { using type = Game::Sys::CryptSystem; };
template<> struct Store::SystemTraits<Store::Type::DiffusionLtdAggrSystem>   { using type = ProcGen::DLASystem; };
template<> struct Store::SystemTraits<Store::Type::DowsingGuideSystem>       { using type = ProcGen::DowsingGuideSystem; };
template<> struct Store::SystemTraits<Store::Type::FootstepSystem>           { using type = FootstepSystem; };
template<> struct Store::SystemTraits<Store::Type::FumeSystem>               { using type = FumeSystem; };
template<> struct Store::SystemTraits<Store::Type::GraveSystem>              { using type = GraveSystem; };
template<> struct Store::SystemTraits<Store::Type::FlyingSystem>             { using type = FlyingSystem; };
template<> struct Store::SystemTraits<Store::Type::GrimoireOverlaySystem>    { using type = GrimoireOverlaySystem; };
template<> struct Store::SystemTraits<Store::Type::WeaponModOverlaySystem>   { using type = WeaponModOverlaySystem; };
template<> struct Store::SystemTraits<Store::Type::HealingSpringSystem>      { using type = HealingSpringSystem; };
template<> struct Store::SystemTraits<Store::Type::InventorySystem>          { using type = InventorySystem; };
template<> struct Store::SystemTraits<Store::Type::ItemSystem>               { using type = ItemSystem; };
template<> struct Store::SystemTraits<Store::Type::RuinSystem>               { using type = RuinSystem; };
template<> struct Store::SystemTraits<Store::Type::CompleteGraveyardPromptOverlaySystem> { using type = CompleteGraveyardPromptOverlaySystem; };
template<> struct Store::SystemTraits<Store::Type::QuitGamePromptOverlaySystem> { using type = QuitGamePromptOverlaySystem; };
template<> struct Store::SystemTraits<Store::Type::LevelCompleteOverlaySystem>  { using type = LevelCompleteOverlaySystem; };
template<> struct Store::SystemTraits<Store::Type::LootSystem>               { using type = LootSystem; };
template<> struct Store::SystemTraits<Store::Type::LightningSystem>          { using type = LightningSystem; };
template<> struct Store::SystemTraits<Store::Type::NpcSystem>                { using type = NpcSystem; };
template<> struct Store::SystemTraits<Store::Type::PauseOverlaySystem>       { using type = PauseOverlaySystem; };
template<> struct Store::SystemTraits<Store::Type::ParticleSystem>           { using type = ParticleSystem; };
template<> struct Store::SystemTraits<Store::Type::PassageSystem>          { using type = Game::Sys::PassageSystem; };
template<> struct Store::SystemTraits<Store::Type::PersistSystem>            { using type = PersistSystem; };
template<> struct Store::SystemTraits<Store::Type::PlantSystem>              { using type = PlantSystem; };
template<> struct Store::SystemTraits<Store::Type::PlayerSystem>             { using type = PlayerSystem; };
template<> struct Store::SystemTraits<Store::Type::LevelGenerator>         { using type = ProcGen::LevelGenerator; };
template<> struct Store::SystemTraits<Store::Type::VillageBuildingGenerator> { using type = ProcGen::VillageBuildingGenerator; };
template<> struct Store::SystemTraits<Store::Type::VillagePathwayGenerator> { using type = ProcGen::VillagePathwayGenerator; };
template<> struct Store::SystemTraits<Store::Type::VillagePropGenerator> { using type = ProcGen::VillagePropGenerator; };
template<> struct Store::SystemTraits<Store::Type::UniversityBuildingGenerator> { using type = ProcGen::UniversityBuildingGenerator; };
template<> struct Store::SystemTraits<Store::Type::DebugOverlaySystem>       { using type = DebugOverlaySystem; };
template<> struct Store::SystemTraits<Store::Type::RenderGameSystem>         { using type = RenderGameSystem; };
template<> struct Store::SystemTraits<Store::Type::HudOverlaySystem>         { using type = HudOverlaySystem; };
template<> struct Store::SystemTraits<Store::Type::ShopOverlaySystem>        { using type = ShopOverlaySystem; };
template<> struct Store::SystemTraits<Store::Type::BarberOverlaySystem>      { using type = BarberOverlaySystem; };
template<> struct Store::SystemTraits<Store::Type::OverlayArbitrationSystem> { using type = OverlayArbitrationSystem; };
template<> struct Store::SystemTraits<Store::Type::RenderMenuSystem>         { using type = RenderMenuSystem; };
template<> struct Store::SystemTraits<Store::Type::VisibilityMaskRenderSystem> { using type = VisibilityMaskRenderSystem; };
template<> struct Store::SystemTraits<Store::Type::SceneInputRouter>         { using type = SceneInputRouter; };
template<> struct Store::SystemTraits<Store::Type::ShaderSystem>             { using type = ShaderSystem; };
template<> struct Store::SystemTraits<Store::Type::ShockwaveSystem>          { using type = ShockwaveSystem; };
template<> struct Store::SystemTraits<Store::Type::ShopSystem>               { using type = ShopSystem; };
template<> struct Store::SystemTraits<Store::Type::SinkHoleHazardSystem>     { using type = SinkHoleHazardSystem; };
template<> struct Store::SystemTraits<Store::Type::WatchmanSystem>           { using type = WatchmanSystem; };
template<> struct Store::SystemTraits<Store::Type::DrKnoxSystem>             { using type = DrKnoxSystem; };
template<> struct Store::SystemTraits<Store::Type::UniversityApparatusSystem> { using type = UniversityApparatusSystem; };
template<> struct Store::SystemTraits<Store::Type::UniversityLeverSystem>    { using type = UniversityLeverSystem; };
template<> struct Store::SystemTraits<Store::Type::UniversityRoomDoorSystem> { using type = UniversityRoomDoorSystem; };
template<> struct Store::SystemTraits<Store::Type::UniversitySecretPassageSystem> { using type = UniversitySecretPassageSystem; };
template<> struct Store::SystemTraits<Store::Type::VillageSignpostSystem>    { using type = VillageSignpostSystem; };
template<> struct Store::SystemTraits<Store::Type::VillageHorseSystem>       { using type = VillageHorseSystem; };
template<> struct Store::SystemTraits<Store::Type::VillageStorageSystem>     { using type = VillageStorageSystem; };
template<> struct Store::SystemTraits<Store::Type::TeleportSystem>           { using type = TeleportSystem; };
template<> struct Store::SystemTraits<Store::Type::TooltipOverlaySystem>     { using type = TooltipOverlaySystem; };
template<> struct Store::SystemTraits<Store::Type::WispSystem>               { using type = WispSystem; };
template<> struct Store::SystemTraits<Store::Type::WormholeSystem>           { using type = WormholeSystem; };
template<> struct Store::SystemTraits<Store::Type::WhirlpoolSystem>          { using type = WhirlpoolSystem; };
// clang-format on

} // namespace Game::Sys

#endif // SRC_SYSTEMS_STORES_SYSTEMSTORE_HPP__
