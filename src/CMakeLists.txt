set(TARGET TheShadesBelow)

add_executable(${TARGET} 
    ${CMAKE_SOURCE_DIR}/src/main.cpp
    ${CMAKE_SOURCE_DIR}/src/Engine.cpp
    ${CMAKE_SOURCE_DIR}/src/Audio/EffectsItem.cpp
    ${CMAKE_SOURCE_DIR}/src/Audio/MusicItem.cpp
    ${CMAKE_SOURCE_DIR}/src/Audio/SoundBank.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/SpriteBase.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/FlameParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/ShockWave.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/SpriteTest.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/Smoke.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/CryptAltarParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/NoteParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/RuneParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/GraveHaloParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/WormholeParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/ObstacleDigParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/PotParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/LightningRodParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/FurnitureExplosionParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/EatingCrumbsParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/PlantLeavesParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/PlantTwigsParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/SkeleBonesParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/CobwebStrandsParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/WatchmanGunfireParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/PlayerHealingParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/AshPileParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/LavaFireballParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/EmberParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Particle/CurseTabletParticleSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Crypt/RoomBase.cpp
    ${CMAKE_SOURCE_DIR}/src/Debug/AssertHandler.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/BaseShaderSprite.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/ApparatusPulseShader.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/TitleScreenShader.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/DarkModeShader.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/DrippingBloodShader.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/CryptFloodShader.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/FloodWaterShader.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/NightStaticShader.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/MistShader.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/CircularDistortionShader.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/RedVignetteShader.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/TunnelVisionShader.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/DizzyEchoShader.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/DollyZoomShader.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/ScreenShudderShader.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/FumeShader.cpp
    ${CMAKE_SOURCE_DIR}/src/Sprites/SpriteSheet.cpp
    ${CMAKE_SOURCE_DIR}/src/Sprites/FloorMesh.cpp
    ${CMAKE_SOURCE_DIR}/src/Sprites/Shockwave.cpp
    ${CMAKE_SOURCE_DIR}/src/Sprites/CircleSegment.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ArrowSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/BurrSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ProcGen/LevelGenerator.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ProcGen/VillageBuildingGenerator.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ProcGen/VillagePathwayGenerator.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ProcGen/VillagePropGenerator.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ProcGen/UniversityBuildingGenerator.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ProcGen/UniversityLeverRouter.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ProcGen/CellAutomataSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ProcGen/DLASystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ProcGen/PassageSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ProcGen/PassageAlgorithms.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ProcGen/DoglegMarkerSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ProcGen/DowsingGuideSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/RenderSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/RenderGameSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/RenderMenuSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/BaseOverlaySystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/DebugOverlaySystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/GrimoireOverlaySystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/WeaponModOverlaySystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/HudOverlaySystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/OverlayArbitrationSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/PauseOverlaySystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/BarrelOverlayBase.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/CartOverlaySystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/YesNoModalOverlaySystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/CompleteGraveyardPromptOverlaySystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/QuitGamePromptOverlaySystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/LevelCompleteOverlaySystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/ShopOverlaySystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/BarberOverlaySystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/TooltipOverlaySystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/UiLayout.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/VisibilityMaskRenderSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Render/ZOrderQueue.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/AnimSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/BaseSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ActionSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/PlantSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/InventorySystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/FootstepSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/PersistSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/PlayerSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/TeleportSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Threats/BombSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Threats/NpcSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Threats/WatchmanSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Threats/DrKnoxSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/UniversityLeverSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/UniversityApparatusSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/UniversityRoomDoorSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/UniversitySecretPassageSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/VillageSignpostSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/VillageHorseSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/VillageStorageSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Threats/WispSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Threats/HazardFieldSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Threats/SinkHoleHazardSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Threats/CorruptionHazardSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Threats/FumeSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Threats/AttractorSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Threats/WormholeSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Threats/WhirlpoolSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Threats/LightningSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/GraveSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/AltarSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/LootSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/CryptSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Crypt/Variants/CryptVariant.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Crypt/Variants/CryptVariantArbiter.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Crypt/Variants/ClassicCryptVariant.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Crypt/Variants/FixedCryptVariant.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Crypt/Variants/SpiderCryptVariant.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Crypt/Variants/FloodedCryptVariant.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/HealingSpringSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/RuinSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ShopSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ItemSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/FlyingSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Stores/ItemStore.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Stores/NpcStore.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Stores/ApparatusStore.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Stores/FontStore.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Stores/SpriteStore.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Stores/StoreSingleton.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Stores/SystemStore.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ParticleSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/ShaderSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/CartHorseSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Systems/Threats/ShockwaveSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/SceneInputRouter.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/SceneManager.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/Scenes/GraveyardScene.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/Scenes/VillageScene.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/Scenes/SettingsMenuScene.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/Scenes/GameOverScene.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/Scenes/GameCompleteScene.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/Scenes/TitleScene.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/Scenes/LevelCompleteScene.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/Scenes/CryptScene.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/Scenes/BarberSurgeonScene.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/Scenes/RuinSceneLowerFloor.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/Scenes/RuinSceneUpperFloor.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/Scenes/ShopScene.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/Scenes/UniversityScene.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/SceneData.cpp
    ${CMAKE_SOURCE_DIR}/src/SceneControl/RegistryTransfer.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/PlayerFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/NpcFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/LootFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/ObstacleFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/UniversityFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/BombFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/LightningFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/ItemFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/CryptFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/AltarFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/WallFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/FootstepFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/RuinFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/PlantFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/MultiblockFactoryAltarGrave.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/MultiblockFactoryCrypt.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/MultiblockFactoryRuinStairs.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/MultiblockFactoryRuinBuildings.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/MultiblockFactorySpring.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/MultiblockFactoryPlant.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/MultiblockFactoryCart.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/MultiblockFactoryHorse.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/MultiblockFactoryLevelComplete.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/MultiblockFactoryVillage.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/MultiblockFactoryUniversity.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/ShaderFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/ToxicityFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/ParticleFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Factory/PathfindingFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/Utils/Utils.cpp
    ${CMAKE_SOURCE_DIR}/src/Utils/ImGuiTheme.cpp
    ${CMAKE_SOURCE_DIR}/src/Utils/Maths.cpp
    ${CMAKE_SOURCE_DIR}/src/Utils/Player.cpp
    ${CMAKE_SOURCE_DIR}/src/Utils/Fractal.cpp
    ${CMAKE_SOURCE_DIR}/src/Utils/Grid.cpp
    ${CMAKE_SOURCE_DIR}/src/Utils/Npc.cpp
    ${CMAKE_SOURCE_DIR}/src/Utils/Collision.cpp
    ${CMAKE_SOURCE_DIR}/src/Utils/Sight.cpp
    ${CMAKE_SOURCE_DIR}/src/Utils/Obstacle.cpp
    ${CMAKE_SOURCE_DIR}/src/Utils/Crypt.cpp
    ${CMAKE_SOURCE_DIR}/src/Utils/University.cpp
    ${CMAKE_SOURCE_DIR}/src/Utils/JsonDeserializer.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Font.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Persistent/BasePersistent.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Persistent/BasePersistentScalar.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Stats/ActionSet.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Stats/BaseAction.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Stats/PlayerStats.cpp
    ${CMAKE_SOURCE_DIR}/src/PathFinding/SpatialHashGrid.cpp
    ${CMAKE_SOURCE_DIR}/src/PathFinding/AStar.cpp
    ${CMAKE_SOURCE_DIR}/src/PathFinding/BreadthFirst.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Toxicity/Toxidrome.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Npc/Footprint.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Inventory/Grimoire.cpp
    ${CMAKE_SOURCE_DIR}/src/Components/Inventory/WorldItem.cpp
)

target_precompile_headers(TheShadesBelow PRIVATE

    # Must come first: defines ENTT_ASSERT before EnTT's config.h, so EnTT asserts go through Debug::assert_handler
    <Debug/AssertHandler.hpp>

    # STL
    <vector>
    <queue>
    <set>
    <string>
    <memory>
    <algorithm>
    <functional>
    
    # Heavy external libraries
    <entt/entity/registry.hpp>
    <entt/entt.hpp>
    <SFML/Graphics.hpp>
    <SFML/System/Vector2.hpp>
    <spdlog/spdlog.h>
)

target_link_libraries(${TARGET} PRIVATE
    SFML::Graphics
    SFML::Audio
    spdlog::spdlog
    EnTT
    $<$<PLATFORM_ID:Windows>:dbghelp>
    ImGui-SFML::ImGui-SFML
    nlohmann_json::nlohmann_json
    TracyClient
)

# std::stacktrace needs libstdc++exp, which gcc-toolset on EL8 (.devcontainer/almalinux8) doesn't ship.
# Detect it here; without it, Debug::stack_trace() falls back to glibc backtrace() (see Debug/AssertHandler.cpp)
include(CheckCXXSourceCompiles)
set(CMAKE_REQUIRED_FLAGS "-std=c++2c")
set(CMAKE_REQUIRED_LIBRARIES stdc++exp)
check_cxx_source_compiles("
    #include <stacktrace>
    int main() { return static_cast<int>( std::stacktrace::current().size() ); }
" TSB_HAS_STD_STACKTRACE)
unset(CMAKE_REQUIRED_FLAGS)
unset(CMAKE_REQUIRED_LIBRARIES)

if(TSB_HAS_STD_STACKTRACE)
    target_link_libraries(${TARGET} PRIVATE stdc++exp)
    target_compile_definitions(${TARGET} PRIVATE TSB_HAS_STD_STACKTRACE=1)
else()
    message(STATUS "std::stacktrace unavailable (no libstdc++exp) - using fallback")
    # export symbols so backtrace_symbols() can resolve function names
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        target_link_options(${TARGET} PRIVATE -rdynamic)
    endif()
endif()
target_include_directories(${TARGET} SYSTEM PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${FETCHCONTENT_BASE_DIR}/imgui-src
    $<$<STREQUAL:${TARGET_TRIPLET},x86_64-w64-mingw32>:/usr/x86_64-w64-mingw32/include/GL/>
)

target_compile_options(${TARGET} PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:
        -std=c++2c
        -Werror                                     # treat warnings as errors
        -Wpedantic                                  # enable all warnings demanded by ISO C++ standard
        -Wall                                       # enable all warnings
        -Wextra                                     # enable extra warnings
        -ftrivial-auto-var-init=zero                # initialize all automatic variables to zero
        $<$<CONFIG:Debug>:-D_GLIBCXX_ASSERTIONS>    # enable libstdc++ lightweight bounds-checking (debug only)
        # mingw limits object data sizes so enable large object files (fixes 'file too big' error)
        $<$<STREQUAL:${TARGET_TRIPLET},x86_64-w64-mingw32>:-Wa,-mbig-obj>
    >
)

# EnTT asserts are active in all configs (incl. Release) and go through Debug::assert_handler, so failures are logged;
# see ENTT_ASSERT in Debug/AssertHandler.hpp. Defining this would remove them, turning misuse into UB.
# target_compile_definitions(${TARGET} PUBLIC ENTT_DISABLE_ASSERT)


# Restart this workspace's clangd after the game relinks, so its background index picks up added/removed files.
# The VS Code clangd extension starts a fresh server by itself.
option(RESTART_CLANGD_AFTER_BUILD "Restart this workspace's clangd after TheShadesBelow is rebuilt" ON)
if(RESTART_CLANGD_AFTER_BUILD AND CMAKE_HOST_UNIX)
    # this doesn't force clangd restart so disabled for now
    # add_custom_command( TARGET ${TARGET} POST_BUILD
    #     COMMAND ${CMAKE_COMMAND} -DSRC_DIR=${CMAKE_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/cmake/RestartClangd.cmake
    #     VERBATIM )
endif()
