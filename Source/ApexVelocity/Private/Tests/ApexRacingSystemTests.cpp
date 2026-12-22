#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Core/ApexGameModeBase.h"
#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerState.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "Racing/ApexTrackLimitsComponent.h"
#include "Tests/AutomationCommon.h"
#include "Track/ApexLapTimingComponent.h"
#include "Track/ApexTrackManager.h"
#include "Track/ApexTrackSpline.h"
#include "UI/ApexRaceHUDWidget.h"
#include "UI/ApexRaceResultsWidget.h"
#include "UI/ApexTrackMinimapWidget.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FApexRacingSystemLifecycleTest,
	"ApexVelocity.Racing.CountdownPositionsPenaltiesResults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FApexRacingSystemLifecycleTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Created test world"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* TestWorld = WorldWrapper.GetTestWorld();
	if (!TestWorld)
	{
		return false;
	}

	TestWorld->GetWorldSettings()->DefaultGameMode = AApexGameModeBase::StaticClass();
	const FURL RaceURL(nullptr, TEXT("/Game/ApexVelocity/Maps/L_TestCircuit?Laps=2"), TRAVEL_Absolute);
	TestTrue(TEXT("Initialized GameMode via URL"), TestWorld->SetGameMode(RaceURL));

	AApexGameModeBase* GM = TestWorld->GetAuthGameMode<AApexGameModeBase>();
	TestNotNull(TEXT("AuthGameMode is AApexGameModeBase"), GM);
	if (!GM)
	{
		WorldWrapper.DestroyTestWorld(false);
		return false;
	}

	// Verify URL option parsing (?Laps=2?AI=0) via InitGame before BeginPlay
	FString InitError;
	GM->InitGame(TEXT("/Game/ApexVelocity/Maps/L_TestCircuit"), TEXT("?Laps=2?AI=0"), InitError);
	TestEqual(TEXT("URL ?Laps=2 configured TotalRaceLaps == 2"), GM->GetTotalRaceLaps(), 2);
	TestEqual(TEXT("URL ?AI=0 configured AIOpponentCount == 0"), GM->GetAIOpponentCount(), 0);

	// Spawn TrackSpline and TrackManager before BeginPlay
	AApexTrackSpline* TrackSpline = TestWorld->SpawnActor<AApexTrackSpline>(FVector::ZeroVector, FRotator::ZeroRotator);
	AApexTrackManager* TrackManager = TestWorld->SpawnActor<AApexTrackManager>(FVector::ZeroVector, FRotator::ZeroRotator);
	TestNotNull(TEXT("TrackSpline spawned"), TrackSpline);
	TestNotNull(TEXT("TrackManager spawned"), TrackManager);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());

	AApexGameStateBase* GS = TestWorld->GetGameState<AApexGameStateBase>();
	TestNotNull(TEXT("GameState is AApexGameStateBase"), GS);
	if (!GS)
	{
		WorldWrapper.EndPlayInTestWorld();
		WorldWrapper.DestroyTestWorld(false);
		return false;
	}

	TestEqual(TEXT("Race starts in Countdown phase"), GS->GetRacePhase(), EApexRacePhase::Countdown);
	TestEqual(TEXT("GameState synced TotalRaceLaps == 2"), GS->GetTotalRaceLaps(), 2);
	TestTrue(TEXT("Launch locked during countdown"), GS->IsRaceStartLocked());

	// Configurable lap count API check (set to 3 then back to 2)
	GM->SetTotalRaceLaps(3);
	TestEqual(TEXT("GameState updated to 3 laps"), GS->GetTotalRaceLaps(), 3);
	GM->SetTotalRaceLaps(2);
	TestEqual(TEXT("GameState restored to 2 laps"), GS->GetTotalRaceLaps(), 2);

	// Spawn 2 Formula vehicles with PlayerStates on grid slots 0 and 1
	USkeletalMesh* FormulaMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/ApexVelocity/Vehicles/SKM_ApexFormulaCar.SKM_ApexFormulaCar"));
	TestNotNull(TEXT("Loaded SKM_ApexFormulaCar"), FormulaMesh);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const FTransform Slot0 = TrackManager->GetGridSpawnTransform(0);
	const FTransform Slot1 = TrackManager->GetGridSpawnTransform(1);

	AApexFormulaVehicle* CarA = TestWorld->SpawnActor<AApexFormulaVehicle>(Slot0.GetLocation(), Slot0.GetRotation().Rotator(), SpawnParams);
	AApexFormulaVehicle* CarB = TestWorld->SpawnActor<AApexFormulaVehicle>(Slot1.GetLocation(), Slot1.GetRotation().Rotator(), SpawnParams);
	TestNotNull(TEXT("CarA spawned"), CarA);
	TestNotNull(TEXT("CarB spawned"), CarB);

	AApexPlayerState* PSA = TestWorld->SpawnActor<AApexPlayerState>();
	AApexPlayerState* PSB = TestWorld->SpawnActor<AApexPlayerState>();
	PSA->SetPlayerName(TEXT("Driver_A"));
	PSB->SetPlayerName(TEXT("Driver_B"));
	CarA->SetPlayerState(PSA);
	CarB->SetPlayerState(PSB);

	if (FormulaMesh)
	{
		CarA->GetMesh()->SetSkeletalMesh(FormulaMesh);
		CarB->GetMesh()->SetSkeletalMesh(FormulaMesh);
		CarA->GetApexMovement()->RecreatePhysicsState();
		CarB->GetApexMovement()->RecreatePhysicsState();
	}
	CarA->GetApexMovement()->SetRequiresControllerForInputs(false);
	CarB->GetApexMovement()->SetRequiresControllerForInputs(false);
	CarA->GetApexMovement()->SetTargetGear(1, true);
	CarB->GetApexMovement()->SetTargetGear(1, true);

	CarA->GetLapTimingComponent()->ConfigureCheckpoints(4);
	CarB->GetLapTimingComponent()->ConfigureCheckpoints(4);

	// 1. Verify countdown lights progression and launch lock hold
	for (int32 Step = 0; Step < 90; ++Step) // 1.5s -> should have 1 red light lit, still locked
	{
		CarA->GetApexMovement()->SetThrottleInput(1.0f);
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	TestEqual(TEXT("Phase still Countdown at 1.5s"), GS->GetRacePhase(), EApexRacePhase::Countdown);
	TestTrue(TEXT("At least 1 red light illuminated at 1.5s"), GS->GetCountdownLightsLit() >= 1);
	TestTrue(TEXT("CarA speed held near 0 during red lights"), CarA->GetApexMovement()->GetSpeedKMH() < 2.0f);

	// Advance remaining countdown duration + 1.6s racing (~5.0s more -> total ~6.5s vs 4.9s Lights Out)
	for (int32 Step = 0; Step < 300; ++Step)
	{
		CarA->GetApexMovement()->SetThrottleInput(1.0f);
		CarB->GetApexMovement()->SetThrottleInput(1.0f);
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}

	AddInfo(FString::Printf(TEXT("Post-countdown launch Speed=%.1f km/h"), CarA->GetApexMovement()->GetSpeedKMH()));
	TestEqual(TEXT("Phase transitioned to Racing after Lights Out"), GS->GetRacePhase(), EApexRacePhase::Racing);
	TestTrue(TEXT("AreLightsOut is true"), GS->AreLightsOut());
	TestFalse(TEXT("Race start unlocked"), GS->IsRaceStartLocked());
	TestTrue(TEXT("CarA accelerated after Lights Out (> 15 km/h)"), CarA->GetApexMovement()->GetSpeedKMH() > 15.0f);

	// 2. Verify Track Limits warnings, lap invalidation, and +5.0s penalty escalation
	UApexTrackLimitsComponent* LimitsA = CarA->GetTrackLimitsComponent();
	TestNotNull(TEXT("TrackLimitsComponent present"), LimitsA);
	const FVector OffTrackLoc = TrackSpline->GetStartingGridTransform(0).GetLocation() + FVector(0.0f, 1800.0f, 0.0f);
	const FVector OnTrackLoc = TrackSpline->GetStartingGridTransform(0).GetLocation();

	// Start Lap 1 cleanly first
	CarA->GetLapTimingComponent()->NotifyCheckpointCrossedAtTime(0, true, 10.0);
	CarB->GetLapTimingComponent()->NotifyCheckpointCrossedAtTime(0, true, 10.2);

	// Trigger 4 separate off-track excursions at racing speed (> 20 km/h)
	for (int32 Violation = 1; Violation <= 4; ++Violation)
	{
		LimitsA->EvaluateLocationAtSpeed(OffTrackLoc, 140.0f, 0.05f, true);
		TestEqual(TEXT("Warning count incremented"), LimitsA->GetWarningCount(), Violation);
		TestFalse(TEXT("Current lap invalidated on track limit breach"), CarA->GetLapTimingComponent()->IsCurrentLapValid());

		// Re-enter track for 0.35s to re-arm detector
		LimitsA->EvaluateLocationAtSpeed(OnTrackLoc, 140.0f, 0.35f, true);
	}
	TestEqual(TEXT("4th violation issued +5.0s penalty"), PSA->GetTotalPenaltySeconds(), 5.0f);
	TestEqual(TEXT("PenaltyHistory recorded 4 entries"), PSA->GetPenaltyHistory().Num(), 4);

	// 3. Verify live standings & gap calculation (CarA completes Lap 1 ahead of CarB)
	for (int32 CP = 1; CP <= 3; ++CP)
	{
		CarA->GetLapTimingComponent()->NotifyCheckpointCrossedAtTime(CP, false, 20.0 + CP * 10.0);
	}
	CarA->GetLapTimingComponent()->NotifyCheckpointCrossedAtTime(0, true, 65.0); // CarA finishes Lap 1
	GM->EvaluateRaceProgress(66.0);

	TestEqual(TEXT("Standings contains 2 drivers"), GS->GetStandings().Num(), 2);
	if (GS->GetStandings().Num() == 2)
	{
		TestEqual(TEXT("CarA leads on track during Lap 2"), GS->GetStandings()[0].DriverName, FString(TEXT("Driver_A")));
		TestEqual(TEXT("Driver A position == 1"), PSA->GetRacePosition(), 1);
		TestEqual(TEXT("Driver B position == 2"), PSB->GetRacePosition(), 2);
		TestTrue(TEXT("P2 has positive GapToLeaderSeconds"), GS->GetStandings()[1].GapToLeaderSeconds > 0.0);
	}

	// 4. Verify race completion and effective-time classification including penalties
	// CarA finishes Lap 2 earlier on track at t = 121.0s, but carries a +5.0s penalty
	for (int32 CP = 1; CP <= 3; ++CP)
	{
		CarA->GetLapTimingComponent()->NotifyCheckpointCrossedAtTime(CP, false, 78.0 + CP * 12.0);
	}
	CarA->GetLapTimingComponent()->NotifyCheckpointCrossedAtTime(0, true, 121.0);
	GM->EvaluateRaceProgress(121.0);
	TestTrue(TEXT("Driver A marked finished first on track"), PSA->HasFinishedRace());

	// CarB finishes Lap 1 and Lap 2 clean (0s penalty) at t = 123.0s -> overtakes CarA via effective time!
	for (int32 CP = 1; CP <= 3; ++CP)
	{
		CarB->GetLapTimingComponent()->NotifyCheckpointCrossedAtTime(CP, false, 25.0 + CP * 12.0);
	}
	CarB->GetLapTimingComponent()->NotifyCheckpointCrossedAtTime(0, true, 68.0);
	for (int32 CP = 1; CP <= 3; ++CP)
	{
		CarB->GetLapTimingComponent()->NotifyCheckpointCrossedAtTime(CP, false, 80.0 + CP * 12.0);
	}
	CarB->GetLapTimingComponent()->NotifyCheckpointCrossedAtTime(0, true, 123.0);
	GM->EvaluateRaceProgress(123.0);
	TestEqual(TEXT("Race phase transitioned to Finished"), GS->GetRacePhase(), EApexRacePhase::Finished);
	TestTrue(TEXT("Driver B marked finished"), PSB->HasFinishedRace());

	// Because both finished in EvaluateRaceProgress(124.0) at same RaceElapsed + Penalties, Driver B (+0s) beats Driver A (+5s)!
	if (GS->GetStandings().Num() == 2)
	{
		TestEqual(TEXT("Penalty-free Driver_B wins classification"), GS->GetStandings()[0].DriverName, FString(TEXT("Driver_B")));
		TestEqual(TEXT("Penalized Driver_A classified P2"), GS->GetStandings()[1].DriverName, FString(TEXT("Driver_A")));
	}

	// 5. Verify UMG HUD and Results widgets build clean Slate hierarchies & bind Finished data
	UApexRaceHUDWidget* HUDWidget = CreateWidget<UApexRaceHUDWidget>(TestWorld, UApexRaceHUDWidget::StaticClass());
	TestNotNull(TEXT("Created UApexRaceHUDWidget"), HUDWidget);
	if (HUDWidget)
	{
		HUDWidget->TakeWidget();
		HUDWidget->ShowStewardAlert(TEXT("TRACK LIMITS WARNING"), false);
		HUDWidget->RefreshHUDData(0.016f);
		TestFalse(TEXT("HUD position text populated"), HUDWidget->GetDisplayedPositionText().IsEmpty());

		UApexTrackMinimapWidget* Minimap = HUDWidget->GetTrackMinimap();
		TestNotNull(TEXT("TrackMinimap embedded inside Race HUD"), Minimap);
		if (Minimap)
		{
			TestTrue(TEXT("Minimap sampled closed-loop circuit spline"), Minimap->GetCachedTrackPointCount() >= 25);
			TestEqual(TEXT("Minimap tracks both spawned cars"), Minimap->GetTrackedVehicleMarkerCount(), 2);
		}
	}

	UApexRaceResultsWidget* ResultsWidget = CreateWidget<UApexRaceResultsWidget>(TestWorld, UApexRaceResultsWidget::StaticClass());
	TestNotNull(TEXT("Created UApexRaceResultsWidget"), ResultsWidget);
	if (ResultsWidget)
	{
		ResultsWidget->TakeWidget();
		ResultsWidget->RefreshClassification(GS);
		TestEqual(TEXT("Results widget renders 2 driver rows"), ResultsWidget->GetClassificationRowCount(), 2);
		TestTrue(TEXT("Results subtitle reflects configured 2 laps"), ResultsWidget->GetHeaderSubtitleText().Contains(TEXT("2 LAPS")));
	}

	// 6. Verify RestartCurrentRace resets countdown, penalties, and laps
	GM->RestartCurrentRace();
	TestEqual(TEXT("Restart resets phase to Countdown"), GS->GetRacePhase(), EApexRacePhase::Countdown);
	TestEqual(TEXT("Restart clears Driver_A warnings"), PSA->GetTrackLimitWarnings(), 0);
	TestEqual(TEXT("Restart clears Driver_A penalties"), PSA->GetTotalPenaltySeconds(), 0.0f);
	TestEqual(TEXT("Restart clears Driver_A completed laps"), CarA->GetLapTimingComponent()->GetCompletedLapsCount(), 0);

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(false);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
