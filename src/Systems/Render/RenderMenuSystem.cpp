

#include <Components/Persistent/AltarOfferingCooldown.hpp>
#include <Components/Persistent/AltarSummonOfferingCooldown.hpp>
#include <Components/Persistent/ArmedBlinkFreq.hpp>
#include <Components/Persistent/ArmedBlockColourBorder.hpp>
#include <Components/Persistent/ArmedBlockColourFill.hpp>
#include <Components/Persistent/ArmedOffDelay.hpp>
#include <Components/Persistent/ArmedOnDelay.hpp>
#include <Components/Persistent/AzazelFireballArc.hpp>
#include <Components/Persistent/AzazelFireballColour.hpp>
#include <Components/Persistent/AzazelFireballCooldown.hpp>
#include <Components/Persistent/AzazelFireballDamage.hpp>
#include <Components/Persistent/AzazelFireballSpeed.hpp>
#include <Components/Persistent/BloodMinChance.hpp>
#include <Components/Persistent/BombBonus.hpp>
#include <Components/Persistent/BombDamage.hpp>
#include <Components/Persistent/BombsExhumeGraves.hpp>
#include <Components/Persistent/BombsIgnitePlants.hpp>
#include <Components/Persistent/BowReleaseWear.hpp>
#include <Components/Persistent/BradycardiaHealthDmgPerSec.hpp>
#include <Components/Persistent/BradycardiaMovementSpeed.hpp>
#include <Components/Persistent/BurrExpiry.hpp>
#include <Components/Persistent/BurrSlowFactor.hpp>
#include <Components/Persistent/BurrThrowCooldown.hpp>
#include <Components/Persistent/CameraSmoothSpeed.hpp>
#include <Components/Persistent/CobwebSlowFactor.hpp>
#include <Components/Persistent/CorruptionDamage.hpp>
#include <Components/Persistent/CorruptionSeed.hpp>
#include <Components/Persistent/CorruptionSpreadPeriod.hpp>
#include <Components/Persistent/CryptCorruptionSpreadPeriod.hpp>
#include <Components/Persistent/CryptDarkTorchRadiusScale.hpp>
#include <Components/Persistent/CryptFloodDeepSlowFactor.hpp>
#include <Components/Persistent/CryptMaxSpiders.hpp>
#include <Components/Persistent/CryptNpcSpawnCount.hpp>
#include <Components/Persistent/CryptShuffleTimeout.hpp>
#include <Components/Persistent/CryptSinkholeSpreadPeriod.hpp>
#include <Components/Persistent/CryptSpiderChaseRange.hpp>
#include <Components/Persistent/CryptVariantOverride.hpp>
#include <Components/Persistent/DespairHealthDmgPerSec.hpp>
#include <Components/Persistent/DiggingCooldownThreshold.hpp>
#include <Components/Persistent/DiggingDamagePerHit.hpp>
#include <Components/Persistent/DisplayResolution.hpp>
#include <Components/Persistent/EffectsVolume.hpp>
#include <Components/Persistent/EmberDamage.hpp>
#include <Components/Persistent/FearHealthDmgPerSec.hpp>
#include <Components/Persistent/FlyingLandingOverlap.hpp>
#include <Components/Persistent/FlyingLiftOffset.hpp>
#include <Components/Persistent/FlyingOscillationAmplitude.hpp>
#include <Components/Persistent/FlyingTransitionTime.hpp>
#include <Components/Persistent/FuseDelay.hpp>
#include <Components/Persistent/GlovesWearPerForage.hpp>
#include <Components/Persistent/GrassSlowFactor.hpp>
#include <Components/Persistent/GrassSpawnChance.hpp>
#include <Components/Persistent/GraveClusterExternalPadding.hpp>
#include <Components/Persistent/GraveClusterGridSize.hpp>
#include <Components/Persistent/GraveDampDuration.hpp>
#include <Components/Persistent/GraveDampPlantDamage.hpp>
#include <Components/Persistent/GraveDampPlayerDamage.hpp>
#include <Components/Persistent/GraveDampSpreadPeriod.hpp>
#include <Components/Persistent/GraveDampSpreadRadius.hpp>
#include <Components/Persistent/GraveDropBloodRank.hpp>
#include <Components/Persistent/GraveDropBombTrapRank.hpp>
#include <Components/Persistent/GraveDropCadaverRank.hpp>
#include <Components/Persistent/GraveDropCurseTabletRank.hpp>
#include <Components/Persistent/GraveDropGraveDampRank.hpp>
#include <Components/Persistent/GraveDropNpcTrapRank.hpp>
#include <Components/Persistent/GraveDropTalismanRank.hpp>
#include <Components/Persistent/GraveDropTorchRank.hpp>
#include <Components/Persistent/GraveNumMultiplier.hpp>
#include <Components/Persistent/GraveTripWireChance.hpp>
#include <Components/Persistent/GraveTripWireColour.hpp>
#include <Components/Persistent/GraveTripWireMaxGap.hpp>
#include <Components/Persistent/GraveyardProcGenBirthThreshold.hpp>
#include <Components/Persistent/GraveyardProcGenInitChance.hpp>
#include <Components/Persistent/GraveyardProcGenMaxIterations.hpp>
#include <Components/Persistent/GraveyardProcGenSurvivalThreshold.hpp>
#include <Components/Persistent/GravityWellDiameter.hpp>
#include <Components/Persistent/GravityWellForce.hpp>
#include <Components/Persistent/GrimoireHover.hpp>
#include <Components/Persistent/HallucinogenHealthDmgPerSec.hpp>
#include <Components/Persistent/HazardBalanceOverlap.hpp>
#include <Components/Persistent/HazardBalanceTimeout.hpp>
#include <Components/Persistent/HeldItemOffset.hpp>
#include <Components/Persistent/HeldItemRotation.hpp>
#include <Components/Persistent/HeldItemRotationSouth.hpp>
#include <Components/Persistent/HeldItemRotationWest.hpp>
#include <Components/Persistent/HeldItemScale.hpp>
#include <Components/Persistent/HeldItemSideOffsetX.hpp>
#include <Components/Persistent/HypoxiaHealthDmgPerSec.hpp>
#include <Components/Persistent/InventorySlotCount.hpp>
#include <Components/Persistent/InventorySlotRollover.hpp>
#include <Components/Persistent/InventoryStackSize.hpp>
#include <Components/Persistent/InventorySwapCooldown.hpp>
#include <Components/Persistent/InventoryWearBarFill.hpp>
#include <Components/Persistent/LavaFireballDamage.hpp>
#include <Components/Persistent/LightningDamage.hpp>
#include <Components/Persistent/LightningRodDebrisDamage.hpp>
#include <Components/Persistent/LuckDropRate.hpp>
#include <Components/Persistent/MaxLevelDepth.hpp>
#include <Components/Persistent/MeleeHitCooldown.hpp>
#include <Components/Persistent/MusicVolume.hpp>
#include <Components/Persistent/NpcActivateScale.hpp>
#include <Components/Persistent/NpcCrowFlightSpeed.hpp>
#include <Components/Persistent/NpcCrowGuideApproachDistance.hpp>
#include <Components/Persistent/NpcCrowMaxPerchWait.hpp>
#include <Components/Persistent/NpcCrowPerchRange.hpp>
#include <Components/Persistent/NpcCrowPerchSpeed.hpp>
#include <Components/Persistent/NpcDamageTextOffset.hpp>
#include <Components/Persistent/NpcDrKnoxSpeedMultiplier.hpp>
#include <Components/Persistent/NpcFootstepFadeDelay.hpp>
#include <Components/Persistent/NpcGhostDiagonalMovement.hpp>
#include <Components/Persistent/NpcMimicTint.hpp>
#include <Components/Persistent/NpcPushBack.hpp>
#include <Components/Persistent/NpcRenderOffset.hpp>
#include <Components/Persistent/NpcShockwaveFreq.hpp>
#include <Components/Persistent/NpcShockwaveMaxRadius.hpp>
#include <Components/Persistent/NpcShockwaveResolution.hpp>
#include <Components/Persistent/NpcShockwaveSpeed.hpp>
#include <Components/Persistent/NpcWatchmanConeHalfAngle.hpp>
#include <Components/Persistent/NpcWatchmanConeLength.hpp>
#include <Components/Persistent/NpcWatchmanConeOffset.hpp>
#include <Components/Persistent/NpcWatchmanGunFireRate.hpp>
#include <Components/Persistent/NpcWatchmanGunReloadRate.hpp>
#include <Components/Persistent/NpcWatchmanGunShotCount.hpp>
#include <Components/Persistent/NpcWatchmanIdlePause.hpp>
#include <Components/Persistent/NpcWatchmanIdleWalkMax.hpp>
#include <Components/Persistent/NpcWatchmanSpawnCooldown.hpp>
#include <Components/Persistent/NpcWatchmanSpawnInfamy.hpp>
#include <Components/Persistent/NpcWatchmanSpawnMax.hpp>
#include <Components/Persistent/NpcWatchmanSpottedMemory.hpp>
#include <Components/Persistent/NpcWatchmanSweepAmplitude.hpp>
#include <Components/Persistent/NpcWatchmanSweepSpeed.hpp>
#include <Components/Persistent/PaidHealAmount.hpp>
#include <Components/Persistent/PlantWearPerForage.hpp>
#include <Components/Persistent/PlayerAnimStrideLength.hpp>
#include <Components/Persistent/PlayerCornerAssistTolerance.hpp>
#include <Components/Persistent/PlayerDiagonalGapCatch.hpp>
#include <Components/Persistent/PlayerDiagonalLerpSpeedModifier.hpp>
#include <Components/Persistent/PlayerFootstepAddDelay.hpp>
#include <Components/Persistent/PlayerFootstepFadeDelay.hpp>
#include <Components/Persistent/PlayerFootstepSfxStrideLength.hpp>
#include <Components/Persistent/PlayerLerpInterruptThreshold.hpp>
#include <Components/Persistent/PlayerMovementSpeed.hpp>
#include <Components/Persistent/PlayerOnFireHealthDmgPerSec.hpp>
#include <Components/Persistent/PlayerRenderOffset.hpp>
#include <Components/Persistent/PlayerShortcutLerpSpeedModifier.hpp>
#include <Components/Persistent/PostPullMovementDelay.hpp>
#include <Components/Persistent/PrepopulateGrimoire.hpp>
#include <Components/Persistent/RepelNpcPlayerTint.hpp>
#include <Components/Persistent/ReservedArmedBlockColourBorder.hpp>
#include <Components/Persistent/ReservedArmedBlockColourFill.hpp>
#include <Components/Persistent/ResetTutorial.hpp>
#include <Components/Persistent/RuinMaxSpiders.hpp>
#include <Components/Persistent/RuinProcGenBirthThreshold.hpp>
#include <Components/Persistent/RuinProcGenInitChance.hpp>
#include <Components/Persistent/RuinProcGenMaxIterations.hpp>
#include <Components/Persistent/RuinProcGenSurvivalThreshold.hpp>
#include <Components/Persistent/ShovelGraveDigWear.hpp>
#include <Components/Persistent/ShovelObstacleDigWear.hpp>
#include <Components/Persistent/ShovelPotSmashWear.hpp>
#include <Components/Persistent/ShowDamageText.hpp>
#include <Components/Persistent/ShowHealthBar.hpp>
#include <Components/Persistent/ShowStackMarker.hpp>
#include <Components/Persistent/SinkholeSeed.hpp>
#include <Components/Persistent/SinkholeSpreadPeriod.hpp>
#include <Components/Persistent/StartingDespair.hpp>
#include <Components/Persistent/StartingFear.hpp>
#include <Components/Persistent/StartingHealth.hpp>
#include <Components/Persistent/StartingInfamy.hpp>
#include <Components/Persistent/StartingLuck.hpp>
#include <Components/Persistent/StatChangeDisplayDuration.hpp>
#include <Components/Persistent/StowedTorchLit.hpp>
#include <Components/Persistent/TachycardiaHealthDmgPerSec.hpp>
#include <Components/Persistent/TachycardiaMovementSpeed.hpp>
#include <Components/Persistent/ToxicImmunityMeterFill.hpp>
#include <Components/Persistent/ToxicImmunityMeterShimmer.hpp>
#include <Components/Persistent/ToxicImmunityMeterTint.hpp>
#include <Components/Persistent/UniversityAdminPathColour.hpp>
#include <Components/Persistent/UniversityCorridorExtraLinks.hpp>
#include <Components/Persistent/UniversityCorridorHubClearance.hpp>
#include <Components/Persistent/UniversityDeskChance.hpp>
#include <Components/Persistent/UniversityDeskDecorationChance.hpp>
#include <Components/Persistent/UniversitySecretPassageMaxCount.hpp>
#include <Components/Persistent/UniversitySecretPassageMaxLength.hpp>
#include <Components/Persistent/UniversityTntBarrelMaxCount.hpp>
#include <Components/Persistent/UniversityPassageKeyMaxCount.hpp>
#include <Components/Persistent/UniversityCorridorHubMaxCount.hpp>
#include <Components/Persistent/UniversityCorridorWidth.hpp>
#include <Components/Persistent/UniversityDoorKnockWear.hpp>
#include <Components/Persistent/UniversityMainRoomMaxCount.hpp>
#include <Components/Persistent/UniversityPipePathColour.hpp>
#include <Components/Persistent/UniversityRoomLinkMaxLength.hpp>
#include <Components/Persistent/UniversityRoomMaxArea.hpp>
#include <Components/Persistent/UniversityRoomMinArea.hpp>
#include <Components/Persistent/UniversityUtilityRoomMaxCount.hpp>
#include <Components/Persistent/UniversityWirePathColour.hpp>
#include <Components/Persistent/VenomHealthDmgPerSec.hpp>
#include <Components/Persistent/VertigoHealthDmgPerSec.hpp>
#include <Components/Persistent/VillageBuildingClearance.hpp>
#include <Components/Persistent/VillageBuildingMaxArea.hpp>
#include <Components/Persistent/VillageBuildingMaxCount.hpp>
#include <Components/Persistent/VillageBuildingMinArea.hpp>
#include <Components/Persistent/VillageExteriorPropChance.hpp>
#include <Components/Persistent/VillageFenceLineCount.hpp>
#include <Components/Persistent/VillageMaskHidesWalls.hpp>
#include <Components/Persistent/VillagePathMaxWidth.hpp>
#include <Components/Persistent/VillagePathMinWidth.hpp>
#include <Components/Persistent/VillagePotChance.hpp>
#include <Components/Persistent/VillageSignpostGridDivisions.hpp>
#include <Components/Persistent/VillageStorageChance.hpp>
#include <Components/Persistent/VillageWallItemChance.hpp>
#include <Components/Persistent/WhirlpoolMaxCount.hpp>
#include <Components/Persistent/WhirlpoolWellDiameter.hpp>
#include <Components/Persistent/WhirlpoolWellForce.hpp>
#include <Components/Persistent/WorldHealthBarFill.hpp>
#include <Components/Persistent/WorldHealthBarOffset.hpp>
#include <Components/Persistent/WorldLightRadius.hpp>
#include <Components/Persistent/WormHoleWaitForPlayer.hpp>
#include <Components/Persistent/WormholeAbortThreshold.hpp>
#include <Components/Persistent/WormholeSeed.hpp>
#include <Components/Shader/SpriteOwner.hpp>
#include <Systems/PersistSystem.hpp>
#include <Systems/PersistSystemImpl.hpp>
#include <Systems/Render/RenderMenuSystem.hpp>
#include <Utils/Constants.hpp>
#include <Utils/ImGuiStepSlider.hpp>
#include <Utils/ImGuiTheme.hpp>
#include <Utils/Player.hpp>
#include <Utils/Utils.hpp>

#include <SFML/System/Angle.hpp>
#include <SFML/System/Vector2.hpp>

#include "imgui-SFML.h"
#include <algorithm>
#include <format>
#include <imgui.h>

namespace Game::Sys
{

RenderMenuSystem::~RenderMenuSystem() = default;

void RenderMenuSystem::render_title()
{
  {
    auto display_size = sf::Vector2f( Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg() ) );

    // shaders
    auto shader_view = reg().view<Cmp::Shader::SpriteOwner>();
    for ( auto [entt, shader] : shader_view.each() )
    {
      if ( not shader.sprite ) continue;
      m_window.draw( *shader.sprite );
    }

    // text
    sf::Color txt_color{ 64, 96, 184 };
    sf::Color txt_outline_color{ 48, 48, 48 };

    render_text( "The Shades Below", static_cast<int>( display_size.x / 20 ), { display_size.x * 0.25f, display_size.y * 0.25f }, Alignment::CENTER,
                 2.f, txt_outline_color );

    render_text( "Press <Enter> key to start", static_cast<int>( display_size.x / 40 ), { display_size.x * 0.25f, display_size.y * 0.5f },
                 Alignment::CENTER, 3.f, txt_color );

    render_text( "Press <Q> key to quit", static_cast<int>( display_size.x / 40 ), { display_size.x * 0.25f, ( display_size.y * 0.5f ) + 100.f },
                 Alignment::CENTER, 3.f, txt_color );

    render_text( "Press <S> key for settings", static_cast<int>( display_size.x / 40 ), { display_size.x * 0.25f, ( display_size.y * 0.5f ) + 200.f },
                 Alignment::CENTER, 3.f, txt_color );
  }
}

void RenderMenuSystem::render_settings_search_bar()
{
  const float clear_button_width = ImGui::CalcTextSize( "Clear" ).x + ImGui::GetStyle().FramePadding.x * 2.f;
  ImGui::SetNextItemWidth( ImGui::GetContentRegionAvail().x - clear_button_width - ImGui::GetStyle().ItemSpacing.x );
  if ( ImGui::InputTextWithHint( "##settings_search", "Search settings...", m_settings_filter.InputBuf, IM_ARRAYSIZE( m_settings_filter.InputBuf ) ) )
  {
    m_settings_filter.Build();
  }
  ImGui::SameLine();
  if ( ImGui::Button( "Clear" ) ) { m_settings_filter.Clear(); }
}

bool RenderMenuSystem::settings_filter_matches( std::string_view text ) const
{
  if ( not m_settings_filter.IsActive() or m_section_matches ) return true;
  return m_settings_filter.PassFilter( text.data(), text.data() + text.size() );
}

void RenderMenuSystem::begin_settings_section( const char *title )
{
  m_pending_section = title;
  m_section_matches = m_settings_filter.IsActive() and m_settings_filter.PassFilter( title );
}

void RenderMenuSystem::flush_settings_section()
{
  if ( m_pending_section != nullptr )
  {
    ImGui::SeparatorText( m_pending_section );
    m_pending_section = nullptr;
  }
  m_any_setting_shown = true;
}

template <typename T>
void RenderMenuSystem::render_setting()
{
  auto &setting = Sys::PersistSystem::get<T>( reg() );
  if ( not settings_filter_matches( setting.get_detail() ) and not settings_filter_matches( setting.class_name() ) ) return;
  flush_settings_section();
  setting.render_widget();
}

void RenderMenuSystem::render_settings( sf::Time dt )
{
  sf::Vector2u display_size = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg() );
  sf::Text title_text( m_font, "Settings", display_size.x / 20 );
  title_text.setFillColor( sf::Color::White );
  title_text.setPosition( { 10.f, 10.f } );
  m_window.draw( title_text );

  sf::Text restore_text( m_font, "Press <U> key to undo changes", display_size.x / 40 );
  restore_text.setFillColor( sf::Color::White );
  auto restore_right_align_px = static_cast<float>( display_size.x ) - restore_text.getGlobalBounds().size.x - 10.f;
  restore_text.setPosition( { restore_right_align_px, 30.f } );
  m_window.draw( restore_text );

  sf::Text exit_text( m_font, "Press <Esc> key to go back", display_size.x / 40 );
  exit_text.setFillColor( sf::Color::White );
  auto exit_right_align_px = static_cast<float>( display_size.x ) - exit_text.getGlobalBounds().size.x - 10.f;
  exit_text.setPosition( { exit_right_align_px, 80.f } );
  m_window.draw( exit_text );

  // ImGUI should be rendered last, on top of the SFML draws above
  render_settings_widgets( dt, title_text.getLocalBounds() );
}

const std::vector<sf::Vector2u> RenderMenuSystem::DisplaySettings::resolutions = { { 1920, 1080 }, { 1680, 1050 }, { 1600, 900 }, { 1440, 900 },
                                                                                   { 1366, 768 },  { 1280, 720 },  { 1024, 768 }, { 800, 600 } };

void RenderMenuSystem::render_settings_widgets( sf::Time dt, sf::FloatRect title_text_dimensions )
{
  auto padding_px = 10.f;
  bool resolution_change_pending = false;
  sf::Vector2u pending_resolution;

  // need to make sure we call Update() and Render() every frame
  ImGui::SFML::Update( m_window, dt );
  ImGui::Begin( "Settings", nullptr, kImGuiWindowOptions );
  bool settings_list_open = false;
  try
  {
    // keep imgui window in sync with display resolution updates
    auto &display_resolution = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg() );
    const float kFontScaleFactor = 1280.f;

    ImVec2 window_size = ImVec2( static_cast<float>( display_resolution.x ) - padding_px,
                                 static_cast<float>( display_resolution.y ) - ( title_text_dimensions.size.y * 2 ) - padding_px );
    ImGui::SetWindowSize( "Settings", window_size );
    ImGui::SetWindowPos( "Settings", ImVec2( padding_px, title_text_dimensions.size.y * 2 ) );
    ImGui::SetWindowFontScale( static_cast<float>( display_resolution.x ) / kFontScaleFactor );

    // search bar stays above the scrolling settings list
    render_settings_search_bar();
    ImGui::BeginChild( "##settings_list" );
    settings_list_open = true;
    m_pending_section = nullptr;
    m_section_matches = false;
    m_any_setting_shown = false;

    // a block of settings drawn as one widget (e.g. a vslider row) is shown whole if its title or any member matches
    auto block_matches = [this]( std::string_view title, std::span<Cmp::Persist::BasePersistent<int> *const> settings )
    {
      if ( settings_filter_matches( title ) ) return true;
      return std::ranges::any_of( settings, [this]( auto *setting )
      { return settings_filter_matches( setting->get_detail() ) or settings_filter_matches( setting->class_name() ); } );
    };

    static int current_resolution = 0; // Default to first item

    begin_settings_section( "Display Settings" );
    const bool resolution_shown = settings_filter_matches( "Display Resolution" );
    if ( resolution_shown ) { flush_settings_section(); }
    if ( resolution_shown and ImGui::Combo( "Display Resolution", &current_resolution, DisplaySettings::get, nullptr,
                       static_cast<int>( DisplaySettings::resolutions.size() ) ) )
    {
      // Don't recreate the window here: we're still mid-ImGui-frame (inside Begin/End,
      // before SFML::Render). Recreating it now tears down the GL context that ImGui-SFML's
      // font atlas/device objects are bound to without telling the backend, so the rest of
      // this frame - and every frame after it - renders with stale/dangling GL handles.
      // Defer the actual window recreation until after the frame has been rendered and
      // reinitialize ImGui-SFML against the new context (see below).
      resolution_change_pending = true;
      pending_resolution = DisplaySettings::resolutions[current_resolution];
    }

    render_setting<Cmp::Persist::WorldLightRadius>();
    render_setting<Cmp::Persist::CryptDarkTorchRadiusScale>();

    begin_settings_section( "Player Settings" );

    render_setting<Cmp::Persist::PlayerAnimStrideLength>();
    render_setting<Cmp::Persist::PlayerRenderOffset>();
    render_setting<Cmp::Persist::HeldItemOffset>();
    render_setting<Cmp::Persist::HeldItemSideOffsetX>();
    render_setting<Cmp::Persist::HeldItemRotation>();
    render_setting<Cmp::Persist::HeldItemRotationWest>();
    render_setting<Cmp::Persist::HeldItemRotationSouth>();
    render_setting<Cmp::Persist::HeldItemScale>();
    render_setting<Cmp::Persist::InventorySwapCooldown>();
    render_setting<Cmp::Persist::InventorySlotCount>();
    render_setting<Cmp::Persist::InventoryStackSize>();
    render_setting<Cmp::Persist::InventorySlotRollover>();
    render_setting<Cmp::Persist::ShowHealthBar>();
    render_setting<Cmp::Persist::ShowStackMarker>();
    render_setting<Cmp::Persist::WorldHealthBarFill>();
    render_setting<Cmp::Persist::InventoryWearBarFill>();
    render_setting<Cmp::Persist::WorldHealthBarOffset>();
    render_setting<Cmp::Persist::ShowDamageText>();
    render_setting<Cmp::Persist::NpcDamageTextOffset>();
    render_setting<Cmp::Persist::MeleeHitCooldown>();
    render_setting<Cmp::Persist::StowedTorchLit>();
    render_setting<Cmp::Persist::PlayerMovementSpeed>();
    render_setting<Cmp::Persist::TachycardiaMovementSpeed>();
    render_setting<Cmp::Persist::BradycardiaMovementSpeed>();
    render_setting<Cmp::Persist::PlayerDiagonalLerpSpeedModifier>();
    render_setting<Cmp::Persist::PlayerFootstepAddDelay>();
    render_setting<Cmp::Persist::PlayerFootstepFadeDelay>();
    render_setting<Cmp::Persist::PlayerFootstepSfxStrideLength>();
    render_setting<Cmp::Persist::PlayerShortcutLerpSpeedModifier>();
    render_setting<Cmp::Persist::DiggingCooldownThreshold>();
    render_setting<Cmp::Persist::DiggingDamagePerHit>();
    render_setting<Cmp::Persist::CameraSmoothSpeed>();
    render_setting<Cmp::Persist::PlayerCornerAssistTolerance>();
    render_setting<Cmp::Persist::PlayerDiagonalGapCatch>();
    render_setting<Cmp::Persist::PlayerLerpInterruptThreshold>();
    render_setting<Cmp::Persist::PostPullMovementDelay>();
    render_setting<Cmp::Persist::LuckDropRate>();

    {
      const std::array<Cmp::Persist::BasePersistent<int> *, 5> starting_stats{
          &Sys::PersistSystem::get<Cmp::Persist::StartingHealth>( reg() ),  &Sys::PersistSystem::get<Cmp::Persist::StartingFear>( reg() ),
          &Sys::PersistSystem::get<Cmp::Persist::StartingDespair>( reg() ), &Sys::PersistSystem::get<Cmp::Persist::StartingInfamy>( reg() ),
          &Sys::PersistSystem::get<Cmp::Persist::StartingLuck>( reg() ),
      };
      if ( block_matches( "Starting Stats", starting_stats ) )
      {
        flush_settings_section();
        ImGui::TextUnformatted( "Starting Stats" );
        ImGui::TextDisabled( "applied at the start of every level" );
        render_vslider_row( starting_stats );
      }
    }

    begin_settings_section( "Item Effect Settings" );

    render_setting<Cmp::Persist::RepelNpcPlayerTint>();
    render_setting<Cmp::Persist::ToxicImmunityMeterFill>();
    render_setting<Cmp::Persist::ToxicImmunityMeterTint>();
    render_setting<Cmp::Persist::ToxicImmunityMeterShimmer>();
    render_setting<Cmp::Persist::StatChangeDisplayDuration>();
    render_setting<Cmp::Persist::GrassSlowFactor>();
    render_setting<Cmp::Persist::CobwebSlowFactor>();
    render_setting<Cmp::Persist::CryptFloodDeepSlowFactor>();
    render_setting<Cmp::Persist::WhirlpoolWellDiameter>();
    render_setting<Cmp::Persist::WhirlpoolWellForce>();
    render_setting<Cmp::Persist::WhirlpoolMaxCount>();

    begin_settings_section( "Weapon Wear Settings" );

    render_setting<Cmp::Persist::ShovelObstacleDigWear>();
    render_setting<Cmp::Persist::ShovelPotSmashWear>();
    render_setting<Cmp::Persist::ShovelGraveDigWear>();
    render_setting<Cmp::Persist::BowReleaseWear>();
    render_setting<Cmp::Persist::PlantWearPerForage>();
    render_setting<Cmp::Persist::GlovesWearPerForage>();

    begin_settings_section( "Burr Settings" );

    render_setting<Cmp::Persist::BurrExpiry>();
    render_setting<Cmp::Persist::BurrSlowFactor>();
    render_setting<Cmp::Persist::BurrThrowCooldown>();

    begin_settings_section( "Broom Flight Settings" );

    render_setting<Cmp::Persist::FlyingLiftOffset>();
    render_setting<Cmp::Persist::FlyingOscillationAmplitude>();
    render_setting<Cmp::Persist::FlyingTransitionTime>();
    render_setting<Cmp::Persist::FlyingLandingOverlap>();

    begin_settings_section( "Bomb Settings" );

    render_setting<Cmp::Persist::BombDamage>();
    render_setting<Cmp::Persist::FuseDelay>();
    render_setting<Cmp::Persist::BombsExhumeGraves>();
    render_setting<Cmp::Persist::BombsIgnitePlants>();
    render_setting<Cmp::Persist::ArmedOnDelay>();
    render_setting<Cmp::Persist::ArmedOffDelay>();
    render_setting<Cmp::Persist::ArmedBlockColourBorder>();
    render_setting<Cmp::Persist::ArmedBlockColourFill>();
    render_setting<Cmp::Persist::ReservedArmedBlockColourBorder>();
    render_setting<Cmp::Persist::ReservedArmedBlockColourFill>();
    render_setting<Cmp::Persist::ArmedBlinkFreq>();

    begin_settings_section( "Hazard Settings" );

    render_setting<Cmp::Persist::CorruptionDamage>();
    render_setting<Cmp::Persist::CorruptionSpreadPeriod>();
    render_setting<Cmp::Persist::SinkholeSpreadPeriod>();
    render_setting<Cmp::Persist::CryptCorruptionSpreadPeriod>();
    render_setting<Cmp::Persist::GraveDampDuration>();
    render_setting<Cmp::Persist::GraveDampSpreadPeriod>();
    render_setting<Cmp::Persist::GraveDampSpreadRadius>();
    render_setting<Cmp::Persist::GraveDampPlayerDamage>();
    render_setting<Cmp::Persist::GraveDampPlantDamage>();
    render_setting<Cmp::Persist::CryptSinkholeSpreadPeriod>();
    render_setting<Cmp::Persist::HazardBalanceOverlap>();
    render_setting<Cmp::Persist::HazardBalanceTimeout>();
    render_setting<Cmp::Persist::LightningDamage>();
    render_setting<Cmp::Persist::LavaFireballDamage>();
    render_setting<Cmp::Persist::AzazelFireballDamage>();
    render_setting<Cmp::Persist::AzazelFireballCooldown>();
    render_setting<Cmp::Persist::AzazelFireballSpeed>();
    render_setting<Cmp::Persist::AzazelFireballArc>();
    render_setting<Cmp::Persist::AzazelFireballColour>();
    render_setting<Cmp::Persist::AltarOfferingCooldown>();
    render_setting<Cmp::Persist::AltarSummonOfferingCooldown>();
    render_setting<Cmp::Persist::EmberDamage>();
    render_setting<Cmp::Persist::LightningRodDebrisDamage>();
    render_setting<Cmp::Persist::WormholeSeed>();
    render_setting<Cmp::Persist::WormholeAbortThreshold>();
    render_setting<Cmp::Persist::GravityWellDiameter>();
    render_setting<Cmp::Persist::GravityWellForce>();
    render_setting<Cmp::Persist::WormHoleWaitForPlayer>();
    render_setting<Cmp::Persist::CorruptionSeed>();
    render_setting<Cmp::Persist::SinkholeSeed>();
    render_setting<Cmp::Persist::RuinMaxSpiders>();
    render_setting<Cmp::Persist::CryptShuffleTimeout>();

    begin_settings_section( "Player Damage Settings" );

    render_setting<Cmp::Persist::FearHealthDmgPerSec>();
    render_setting<Cmp::Persist::DespairHealthDmgPerSec>();
    render_setting<Cmp::Persist::HypoxiaHealthDmgPerSec>();
    render_setting<Cmp::Persist::TachycardiaHealthDmgPerSec>();
    render_setting<Cmp::Persist::BradycardiaHealthDmgPerSec>();
    render_setting<Cmp::Persist::VenomHealthDmgPerSec>();
    render_setting<Cmp::Persist::VertigoHealthDmgPerSec>();
    render_setting<Cmp::Persist::HallucinogenHealthDmgPerSec>();
    render_setting<Cmp::Persist::PlayerOnFireHealthDmgPerSec>();

    begin_settings_section( "Loot Settings" );

    render_setting<Cmp::Persist::BombBonus>();

    begin_settings_section( "NPC Settings" );

    render_setting<Cmp::Persist::CryptNpcSpawnCount>();
    render_setting<Cmp::Persist::CryptMaxSpiders>();
    render_setting<Cmp::Persist::CryptSpiderChaseRange>();
    render_setting<Cmp::Persist::CryptVariantOverride>();
    render_setting<Cmp::Persist::NpcShockwaveResolution>();
    render_setting<Cmp::Persist::NpcShockwaveSpeed>();
    render_setting<Cmp::Persist::NpcShockwaveFreq>();
    render_setting<Cmp::Persist::NpcShockwaveMaxRadius>();
    render_setting<Cmp::Persist::NpcWatchmanSpawnMax>();
    render_setting<Cmp::Persist::NpcWatchmanSpawnCooldown>();
    render_setting<Cmp::Persist::NpcWatchmanGunFireRate>();
    render_setting<Cmp::Persist::NpcWatchmanGunReloadRate>();
    render_setting<Cmp::Persist::NpcWatchmanGunShotCount>();
    render_setting<Cmp::Persist::NpcWatchmanSpawnInfamy>();
    render_setting<Cmp::Persist::NpcWatchmanConeHalfAngle>();
    render_setting<Cmp::Persist::NpcWatchmanConeLength>();
    render_setting<Cmp::Persist::NpcWatchmanConeOffset>();
    render_setting<Cmp::Persist::NpcWatchmanSweepSpeed>();
    render_setting<Cmp::Persist::NpcDrKnoxSpeedMultiplier>();
    render_setting<Cmp::Persist::NpcFootstepFadeDelay>();
    render_setting<Cmp::Persist::NpcWatchmanSweepAmplitude>();
    render_setting<Cmp::Persist::NpcWatchmanIdlePause>();
    render_setting<Cmp::Persist::NpcWatchmanIdleWalkMax>();
    render_setting<Cmp::Persist::NpcWatchmanSpottedMemory>();

    auto &npc_push_back = Sys::PersistSystem::get<Cmp::Persist::NpcPushBack>( reg() );
    const float push_back_step = Constants::kGridSizePxF.x;
    const bool push_back_shown = settings_filter_matches( "NPC Push Back Distance" ) or settings_filter_matches( npc_push_back.class_name() );
    if ( push_back_shown ) { flush_settings_section(); }
    if ( push_back_shown and Utils::imgui_step_slider( "NPC Push Back Distance", npc_push_back.get_value_ptr(), npc_push_back.get_min_value_ptr(),
                                   npc_push_back.get_max_value_ptr(), "%.1f pixels", push_back_step ) )
    {
      const float step = push_back_step;
      npc_push_back.get_value() = roundf( npc_push_back.get_value() / step ) * step;
    }

    render_setting<Cmp::Persist::NpcActivateScale>();
    render_setting<Cmp::Persist::NpcMimicTint>();
    render_setting<Cmp::Persist::NpcRenderOffset>();
    render_setting<Cmp::Persist::NpcGhostDiagonalMovement>();
    render_setting<Cmp::Persist::NpcCrowFlightSpeed>();
    render_setting<Cmp::Persist::NpcCrowPerchSpeed>();
    render_setting<Cmp::Persist::NpcCrowPerchRange>();
    render_setting<Cmp::Persist::NpcCrowMaxPerchWait>();
    render_setting<Cmp::Persist::NpcCrowGuideApproachDistance>();

    begin_settings_section( "Audio" );

    render_setting<Cmp::Persist::MusicVolume>();
    render_setting<Cmp::Persist::EffectsVolume>();

    begin_settings_section( "Interface" );

    render_setting<Cmp::Persist::GrimoireHover>();
    render_setting<Cmp::Persist::PrepopulateGrimoire>();

    begin_settings_section( "Tutorial" );

    render_setting<Cmp::Persist::ResetTutorial>();

    begin_settings_section( "Procedural Generation" );

    render_setting<Cmp::Persist::GraveNumMultiplier>();
    render_setting<Cmp::Persist::MaxLevelDepth>();
    render_setting<Cmp::Persist::BloodMinChance>();

    // Grave drop line, one vertical slider per consequence rank, off (-1), worst (0) to best (100)
    {
      const std::array<Cmp::Persist::BasePersistent<int> *, 8> rank_settings{
          &Sys::PersistSystem::get<Cmp::Persist::GraveDropCurseTabletRank>( reg() ), &Sys::PersistSystem::get<Cmp::Persist::GraveDropBombTrapRank>( reg() ),
          &Sys::PersistSystem::get<Cmp::Persist::GraveDropTorchRank>( reg() ),       &Sys::PersistSystem::get<Cmp::Persist::GraveDropNpcTrapRank>( reg() ),
          &Sys::PersistSystem::get<Cmp::Persist::GraveDropBloodRank>( reg() ),       &Sys::PersistSystem::get<Cmp::Persist::GraveDropTalismanRank>( reg() ),
          &Sys::PersistSystem::get<Cmp::Persist::GraveDropCadaverRank>( reg() ),     &Sys::PersistSystem::get<Cmp::Persist::GraveDropGraveDampRank>( reg() ),
      };
      if ( block_matches( "Grave Drop Ranks", rank_settings ) )
      {
        flush_settings_section();
        ImGui::TextUnformatted( "Grave Drop Ranks" );
        ImGui::TextDisabled( "-1 = off, 0 = worst, 100 = best; equal values share a band; applies next level" );
        render_vslider_row( rank_settings );
      }
    }
    render_setting<Cmp::Persist::GraveClusterGridSize>();
    render_setting<Cmp::Persist::GraveTripWireMaxGap>();
    render_setting<Cmp::Persist::GraveTripWireChance>();
    render_setting<Cmp::Persist::GraveTripWireColour>();
    render_setting<Cmp::Persist::GrassSpawnChance>();
    render_setting<Cmp::Persist::GraveClusterExternalPadding>();
    render_setting<Cmp::Persist::VillageBuildingMaxCount>();
    render_setting<Cmp::Persist::VillageBuildingMinArea>();
    render_setting<Cmp::Persist::VillageBuildingMaxArea>();
    render_setting<Cmp::Persist::VillageBuildingClearance>();
    render_setting<Cmp::Persist::VillageSignpostGridDivisions>();
    render_setting<Cmp::Persist::VillageExteriorPropChance>();
    render_setting<Cmp::Persist::VillageFenceLineCount>();
    render_setting<Cmp::Persist::VillageWallItemChance>();
    render_setting<Cmp::Persist::VillageStorageChance>();
    render_setting<Cmp::Persist::VillagePotChance>();
    render_setting<Cmp::Persist::VillagePathMinWidth>();
    render_setting<Cmp::Persist::VillagePathMaxWidth>();
    render_setting<Cmp::Persist::VillageMaskHidesWalls>();
    render_setting<Cmp::Persist::UniversityMainRoomMaxCount>();
    render_setting<Cmp::Persist::UniversityUtilityRoomMaxCount>();
    render_setting<Cmp::Persist::UniversityCorridorHubMaxCount>();
    render_setting<Cmp::Persist::UniversityCorridorHubClearance>();
    render_setting<Cmp::Persist::UniversityCorridorExtraLinks>();
    render_setting<Cmp::Persist::UniversityRoomLinkMaxLength>();
    render_setting<Cmp::Persist::UniversityDeskChance>();
    render_setting<Cmp::Persist::UniversityDeskDecorationChance>();
    render_setting<Cmp::Persist::UniversitySecretPassageMaxCount>();
    render_setting<Cmp::Persist::UniversitySecretPassageMaxLength>();
    render_setting<Cmp::Persist::UniversityTntBarrelMaxCount>();
    render_setting<Cmp::Persist::UniversityPassageKeyMaxCount>();
    render_setting<Cmp::Persist::UniversityDoorKnockWear>();
    render_setting<Cmp::Persist::UniversityCorridorWidth>();
    render_setting<Cmp::Persist::UniversityRoomMinArea>();
    render_setting<Cmp::Persist::UniversityRoomMaxArea>();
    render_setting<Cmp::Persist::UniversityPipePathColour>();
    render_setting<Cmp::Persist::UniversityWirePathColour>();
    render_setting<Cmp::Persist::UniversityAdminPathColour>();
    // UniversityMaskHidesWalls: hidden while the university visibility mask is disabled (see UniversityScene)
    render_setting<Cmp::Persist::PaidHealAmount>();
    render_setting<Cmp::Persist::RuinProcGenInitChance>();
    render_setting<Cmp::Persist::RuinProcGenMaxIterations>();
    render_setting<Cmp::Persist::RuinProcGenBirthThreshold>();
    render_setting<Cmp::Persist::RuinProcGenSurvivalThreshold>();
    render_setting<Cmp::Persist::GraveyardProcGenInitChance>();
    render_setting<Cmp::Persist::GraveyardProcGenMaxIterations>();
    render_setting<Cmp::Persist::GraveyardProcGenBirthThreshold>();
    render_setting<Cmp::Persist::GraveyardProcGenSurvivalThreshold>();
  } catch ( const std::exception &e )
  {
    ImGui::TextColored( ImVec4( 1.0f, 0.0f, 0.0f, 1.0f ), "Error rendering settings: %s", e.what() );
  }
  if ( settings_list_open )
  {
    if ( not m_any_setting_shown ) { ImGui::TextDisabled( "No settings match \"%s\"", m_settings_filter.InputBuf ); }
    ImGui::EndChild();
  }
  ImGui::End();
  ImGui::SFML::Render( m_window );

  if ( resolution_change_pending )
  {
    // Only now, after the frame has been fully rendered with the *old* GL context, is it safe
    // to tear the window down. ImGui::SFML::Shutdown/Init rebuild the backend's font atlas and
    // device objects against the new context - skipping this step is what left ImGui-SFML
    // rendering with dangling GL handles (the cause of the settings menu visually corrupting).
    auto &display_resolution = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg() );
    display_resolution = pending_resolution;

    ImGui::SFML::Shutdown( m_window );
    m_window.create( sf::VideoMode( display_resolution ), "Your Game Title", sf::State::Fullscreen );
    m_window.setVerticalSyncEnabled( true );
    if ( not ImGui::SFML::Init( m_window ) ) { SPDLOG_ERROR( "Failed to reinitialize ImGui-SFML after display resolution change" ); }
    // ImGui::SFML::Init creates a brand new ImGuiContext, so the theme applied at startup
    // (Engine.cpp) doesn't carry over - it has to be re-applied here.
    Game::Utils::apply_imgui_theme();
    // the new context's font atlas only has the default font, so the grimoire's font has to be re-added too
    Game::Utils::load_imgui_fonts();

    auto shader_view = reg().view<Cmp::Shader::SpriteOwner>();
    for ( auto [entt, shader] : shader_view.each() )
    {
      if ( not shader.sprite ) continue;
      if ( shader.sprite->get_tag() == "TitleShader" || shader.sprite->get_tag() == "CircularDistortion" )
      {
        shader.sprite->resize_texture( display_resolution );
        SPDLOG_DEBUG( "Selected resolution: {}x{}", display_resolution.x, display_resolution.y );
      }
    }
  }
}

void RenderMenuSystem::render_vslider_row( std::span<Cmp::Persist::BasePersistent<int> *const> settings )
{
  // every column is as wide as the widest slider or label, so the sliders sit at equal x intervals
  const ImVec2 slider_size( 48.0f, 160.0f );
  float column_width = slider_size.x;
  for ( auto *setting : settings )
    column_width = std::max( column_width, ImGui::CalcTextSize( setting->get_detail_ptr()->c_str() ).x );
  column_width += ImGui::GetStyle().ItemSpacing.x;

  const float row_start_x = ImGui::GetCursorPosX();
  for ( std::size_t i = 0; i < settings.size(); ++i )
  {
    auto &setting = *settings[i];
    const float column_x = row_start_x + column_width * static_cast<float>( i );
    if ( i > 0 ) ImGui::SameLine( column_x );
    ImGui::PushID( &setting );
    ImGui::BeginGroup();
    // centre the slider and its label within the column
    ImGui::SetCursorPosX( column_x + ( column_width - slider_size.x ) * 0.5f );
    Utils::imgui_step_vslider( "##vslider", slider_size, setting.get_value_ptr(), setting.get_min_value_ptr(), setting.get_max_value_ptr(),
                               setting.get_format().empty() ? "%d" : setting.get_format().c_str(), 1 );
    const char *label = setting.get_detail_ptr()->c_str();
    ImGui::SetCursorPosX( column_x + ( column_width - ImGui::CalcTextSize( label ).x ) * 0.5f );
    ImGui::TextUnformatted( label );
    ImGui::EndGroup();
    ImGui::PopID();
  }
}

void RenderMenuSystem::render_defeat_screen()
{
  {

    sf::Vector2u display_size = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg() );

    sf::Text title_text( m_font, "You died...again!", 96 );
    title_text.setFillColor( sf::Color::White );
    title_text.setPosition( { static_cast<float>( display_size.x ) / 4.f, 100.f } );
    m_window.draw( title_text );

    sf::Text start_text( m_font, "Press <R> key to continue", 48 );
    start_text.setFillColor( sf::Color::White );
    start_text.setPosition( { static_cast<float>( display_size.x ) / 4.f, 200.f } );
    m_window.draw( start_text );
  }
}

void RenderMenuSystem::render_game_complete_screen()
{
  // the previous scene may have left its world camera view active
  m_window.setView( m_window.getDefaultView() );
  const sf::Vector2u display_size = Sys::PersistSystem::get<Cmp::Persist::DisplayResolution>( reg() );

  sf::Text title_text( m_font, "Game Complete!", 96 );
  title_text.setFillColor( sf::Color::White );
  title_text.setPosition( { static_cast<float>( display_size.x ) / 4.f, 100.f } );
  m_window.draw( title_text );

  sf::Text continue_text( m_font, "Press <R> key to return to the title screen", 48 );
  continue_text.setFillColor( sf::Color::White );
  continue_text.setPosition( { static_cast<float>( display_size.x ) / 4.f, 200.f } );
  m_window.draw( continue_text );
}

} // namespace Game::Sys