#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Core/ApexGameModeBase.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Tests/AutomationCommon.h"
#include "Track/ApexCheckpoint.h"
#include "Track/ApexLapTimingComponent.h"
#include "Track/ApexTrackManager.h"
#include "Track/ApexTrackSpline.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FApexTrackCircuitAndLapTimingTest,
	"ApexVelocity.Track.CircuitAndLapTiming",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FApexTrackCircuitAndLapTimingTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Created test world"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* TestWorld = WorldWrapper.GetTestWorld();
	if (!TestWorld)
	{
		return false;
	}

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	if (AApexGameModeBase* GM = TestWorld->GetAuthGameMode<AApexGameModeBase>())
	{
		GM->ForceLightsOut();
	}

	// 1. Spawn closed-loop track spline & verify geometry, grid, and track limits
	AApexTrackSpline* TrackSpline = TestWorld->SpawnActor<AApexTrackSpline>(FVector::ZeroVector, FRotator::ZeroRotator);
	TestNotNull(TEXT("AApexTrackSpline spawned"), TrackSpline);
	if (!TrackSpline)
	{
		WorldWrapper.EndPlayInTestWorld();
		WorldWrapper.DestroyTestWorld(false);
		return false;
	}

	const float TrackLengthCm = TrackSpline->GetTrackLengthCm();
	AddInfo(FString::Printf(TEXT("Test Circuit Length: %.1f m"), TrackLengthCm / 100.0f));
	TestTrue(TEXT("Closed-loop circuit length > 1000m"), TrackLengthCm > 100000.0f);

	const FTransform GridSlot0 = TrackSpline->GetStartingGridTransform(0);
	const FTransform GridSlot1 = TrackSpline->GetStartingGridTransform(1);
	TestTrue(TEXT("Grid slot 0 and 1 are laterally staggered"),
		FMath::Abs(GridSlot0.GetLocation().Y - GridSlot1.GetLocation().Y) > 300.0f);
	TestTrue(TEXT("Grid slot 0 is within track limits"), TrackSpline->IsWithinTrackLimits(GridSlot0.GetLocation()));
	TestFalse(TEXT("Point far outside runoff fails track limits"),
		TrackSpline->IsWithinTrackLimits(GridSlot0.GetLocation() + FVector(0.0f, 2000.0f, 0.0f)));

	// 2. Spawn TrackManager and verify ordered checkpoints (0 = Finish Line, 1..3 = Sectors)
	AApexTrackManager* TrackManager = TestWorld->SpawnActor<AApexTrackManager>(FVector::ZeroVector, FRotator::ZeroRotator);
	TestNotNull(TEXT("AApexTrackManager spawned"), TrackManager);
	if (TrackManager)
	{
		TrackManager->InitializeCircuit();
		TestEqual(TEXT("4 ordered checkpoints generated"), TrackManager->GetTotalCheckpoints(), 4);

		const TArray<AApexCheckpoint*>& Checkpoints = TrackManager->GetCheckpoints();
		if (Checkpoints.Num() == 4)
		{
			TestTrue(TEXT("Checkpoint 0 is finish line"), Checkpoints[0]->IsFinishLine());
			TestFalse(TEXT("Checkpoint 1 is intermediate sector"), Checkpoints[1]->IsFinishLine());
			TestEqual(TEXT("Checkpoints ordered ascending"), Checkpoints[2]->GetCheckpointIndex(), 2);
		}
	}

	// 3. Spawn Formula vehicle on Grid Slot 0 and verify it drives cleanly on procedural track collision
	USkeletalMesh* FormulaMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/ApexVelocity/Vehicles/SKM_ApexFormulaCar.SKM_ApexFormulaCar"));
	TestNotNull(TEXT("Loaded SKM_ApexFormulaCar"), FormulaMesh);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AApexFormulaVehicle* Vehicle = TestWorld->SpawnActor<AApexFormulaVehicle>(GridSlot0.GetLocation(), GridSlot0.GetRotation().Rotator(), SpawnParams);
	TestNotNull(TEXT("Vehicle spawned on Grid Slot 0"), Vehicle);

	if (Vehicle && FormulaMesh)
	{
		Vehicle->GetMesh()->SetSkeletalMesh(FormulaMesh);
		UApexVehicleMovementComponent* Movement = Vehicle->GetApexMovement();
		Movement->RecreatePhysicsState();
		Movement->SetRequiresControllerForInputs(false);
		Movement->SetTargetGear(1, true);

		TestTrue(TEXT("Vehicle physics state valid on procedural track"), Movement->HasValidPhysicsState());

		const float StartZ = Vehicle->GetActorLocation().Z;
		for (int32 Step = 0; Step < 60; ++Step)
		{
			Movement->SetThrottleInput(1.0f);
			WorldWrapper.TickTestWorld(1.0f / 60.0f);
		}
		const float EndZ = Vehicle->GetActorLocation().Z;
		const float SpeedKMH = Movement->GetSpeedKMH();
		AddInfo(FString::Printf(TEXT("On-track launch 1.0s: Z=%.1f -> %.1f cm, Speed=%.1f km/h"), StartZ, EndZ, SpeedKMH));
		TestTrue(TEXT("Vehicle supported by procedural track collision (did not fall through)"), EndZ > -50.0f);
		TestTrue(TEXT("Vehicle accelerated on procedural asphalt (> 15 km/h in 1s)"), SpeedKMH > 15.0f);

		// 4. Verify ordered lap & sector timing + anti-shortcutting
		UApexLapTimingComponent* Timing = Vehicle->GetLapTimingComponent();
		TestNotNull(TEXT("LapTimingComponent attached"), Timing);
		if (Timing)
		{
			Timing->ConfigureCheckpoints(4);

			// Out-of-order checkpoint before starting Lap 1 must be ignored
			TestFalse(TEXT("Sector 1 before Start/Finish rejected"), Timing->NotifyCheckpointCrossedAtTime(1, false, 2.0));
			TestEqual(TEXT("Still pre-lap 0"), Timing->GetCurrentLap(), 0);

			// Cross Start/Finish at t = 5.0s -> starts Lap 1
			TestTrue(TEXT("Finish line starts Lap 1"), Timing->NotifyCheckpointCrossedAtTime(0, true, 5.0));
			TestEqual(TEXT("CurrentLap is 1"), Timing->GetCurrentLap(), 1);
			TestEqual(TEXT("NextExpectedCheckpoint is 1"), Timing->GetNextExpectedCheckpoint(), 1);

			// Shortcut attempt (Finish line before checkpoints 1..3) must be rejected
			TestFalse(TEXT("Shortcut Finish crossing rejected"), Timing->NotifyCheckpointCrossedAtTime(0, true, 10.0));
			TestEqual(TEXT("Completed laps still 0"), Timing->GetCompletedLapsCount(), 0);

			// Pass Sectors 1 -> 2 -> 3 -> Finish (0)
			TestTrue(TEXT("Sector 1 passed"), Timing->NotifyCheckpointCrossedAtTime(1, false, 20.5));
			TestTrue(TEXT("Sector 2 passed"), Timing->NotifyCheckpointCrossedAtTime(2, false, 38.2));
			TestTrue(TEXT("Sector 3 passed"), Timing->NotifyCheckpointCrossedAtTime(3, false, 54.7));
			TestTrue(TEXT("Lap 1 finished"), Timing->NotifyCheckpointCrossedAtTime(0, true, 72.345));

			TestEqual(TEXT("Completed laps == 1"), Timing->GetCompletedLapsCount(), 1);
			TestEqual(TEXT("CurrentLap advanced to 2"), Timing->GetCurrentLap(), 2);
			TestTrue(TEXT("Lap 1 time == 67.345s"), FMath::IsNearlyEqual(Timing->GetLastLapTime(), 67.345, 0.001));
			TestTrue(TEXT("Best lap time == 67.345s"), FMath::IsNearlyEqual(Timing->GetBestLapTime(), 67.345, 0.001));
			TestEqual(TEXT("Formatted lap time"), UApexLapTimingComponent::FormatLapTime(67.345), FString(TEXT("01:07.345")));

			// Faster valid Lap 2 (62.655s) updates BestLapTime
			Timing->NotifyCheckpointCrossedAtTime(1, false, 88.0);
			Timing->NotifyCheckpointCrossedAtTime(2, false, 104.0);
			Timing->NotifyCheckpointCrossedAtTime(3, false, 119.0);
			Timing->NotifyCheckpointCrossedAtTime(0, true, 135.0);
			TestTrue(TEXT("Best lap updated to 62.655s"), FMath::IsNearlyEqual(Timing->GetBestLapTime(), 62.655, 0.001));

			// Invalidated Lap 3 even if faster must NOT replace BestLapTime
			Timing->InvalidateCurrentLap();
			Timing->NotifyCheckpointCrossedAtTime(1, false, 145.0);
			Timing->NotifyCheckpointCrossedAtTime(2, false, 155.0);
			Timing->NotifyCheckpointCrossedAtTime(3, false, 165.0);
			Timing->NotifyCheckpointCrossedAtTime(0, true, 175.0);
			TestEqual(TEXT("Completed laps == 3"), Timing->GetCompletedLapsCount(), 3);
			TestTrue(TEXT("Best lap remains 62.655s after invalid lap"), FMath::IsNearlyEqual(Timing->GetBestLapTime(), 62.655, 0.001));

			// 5. Verify Checkpoint overlap trigger integration in world (exit overlap before re-entering CP0)
			if (TrackManager && TrackManager->GetCheckpoints().Num() > 0)
			{
				const FVector CP0Loc = TrackManager->GetCheckpoints()[0]->GetActorLocation();
				Vehicle->SetActorLocation(CP0Loc + FVector(-2500.0f, 0.0f, 15.0f), false, nullptr, ETeleportType::TeleportPhysics);
				WorldWrapper.TickTestWorld(1.0f / 60.0f);
				Timing->ResetTiming();
				Vehicle->SetActorLocation(CP0Loc, false, nullptr, ETeleportType::TeleportPhysics);
				WorldWrapper.TickTestWorld(1.0f / 60.0f);
				TestEqual(TEXT("Trigger overlap started Lap 1"), Timing->GetCurrentLap(), 1);
			}
		}
	}

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(false);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
