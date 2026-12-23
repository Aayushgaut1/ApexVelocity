#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Core/ApexGameModeBase.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "PhysicsEngine/BoxElem.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "Tests/AutomationCommon.h"
#include "UObject/SavePackage.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexFormulaWheel.h"
#include "Vehicle/ApexVehicleMovementComponent.h"
#include "Graphics/ApexVehicleVisualsComponent.h"
#include "Track/ApexTrackSpline.h"

namespace
{
	UPhysicsAsset* EnsureFormulaPhysicsAsset(USkeletalMesh* SkelMesh)
	{
		if (!SkelMesh)
		{
			return nullptr;
		}

		const FString PackageName = TEXT("/Game/ApexVelocity/Vehicles/PA_ApexFormulaCar");
		if (UPhysicsAsset* ExistingPA = LoadObject<UPhysicsAsset>(nullptr, TEXT("/Game/ApexVelocity/Vehicles/PA_ApexFormulaCar.PA_ApexFormulaCar")))
		{
			if (SkelMesh->GetPhysicsAsset() != ExistingPA)
			{
				SkelMesh->SetPhysicsAsset(ExistingPA);
				SkelMesh->MarkPackageDirty();
				UPackage* SkelPkg = SkelMesh->GetOutermost();
				const FString SkelFilename = FPackageName::LongPackageNameToFilename(SkelPkg->GetName(), FPackageName::GetAssetPackageExtension());
				FSavePackageArgs SaveArgs;
				SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
				UPackage::SavePackage(SkelPkg, SkelMesh, *SkelFilename, SaveArgs);
			}
			return ExistingPA;
		}

		UPackage* Package = CreatePackage(*PackageName);
		UPhysicsAsset* PhysAsset = NewObject<UPhysicsAsset>(Package, TEXT("PA_ApexFormulaCar"), RF_Public | RF_Standalone);
		PhysAsset->PreviewSkeletalMesh = SkelMesh;

		USkeletalBodySetup* ChassisBody = NewObject<USkeletalBodySetup>(PhysAsset, TEXT("BodySetup_Root_Chassis"), RF_Transactional);
		ChassisBody->BoneName = TEXT("Root_Chassis");
		ChassisBody->PhysicsType = PhysType_Simulated;
		ChassisBody->CollisionTraceFlag = CTF_UseSimpleAsComplex;

		FKBoxElem BoxElem;
		BoxElem.Center = FVector(15.0f, 0.0f, 40.0f);
		BoxElem.X = 380.0f;
		BoxElem.Y = 120.0f;
		BoxElem.Z = 36.0f;
		ChassisBody->AggGeom.BoxElems.Add(BoxElem);

		PhysAsset->SkeletalBodySetups.Add(ChassisBody);
		PhysAsset->UpdateBodySetupIndexMap();
		PhysAsset->UpdateBoundsBodiesArray();

		SkelMesh->SetPhysicsAsset(PhysAsset);
		SkelMesh->MarkPackageDirty();
		PhysAsset->MarkPackageDirty();
		FAssetRegistryModule::AssetCreated(PhysAsset);

		const FString PAFilename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		UPackage::SavePackage(Package, PhysAsset, *PAFilename, SaveArgs);

		UPackage* SkelPkg = SkelMesh->GetOutermost();
		const FString SkelFilename = FPackageName::LongPackageNameToFilename(SkelPkg->GetName(), FPackageName::GetAssetPackageExtension());
		UPackage::SavePackage(SkelPkg, SkelMesh, *SkelFilename, SaveArgs);

		return PhysAsset;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FApexVehicleFoundationTest,
	"ApexVelocity.Vehicle.Foundation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FApexVehicleFoundationTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("TestWorld created"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* TestWorld = WorldWrapper.GetTestWorld();
	if (!TestWorld)
	{
		return false;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AApexFormulaVehicle* Vehicle = TestWorld->SpawnActor<AApexFormulaVehicle>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	TestNotNull(TEXT("AApexFormulaVehicle spawned"), Vehicle);

	if (Vehicle)
	{
		UApexVehicleMovementComponent* Movement = Vehicle->GetApexMovement();
		TestNotNull(TEXT("UApexVehicleMovementComponent attached"), Movement);

		if (Movement)
		{
			TestEqual(TEXT("Formula chassis mass is 798 kg"), Movement->Mass, 798.0f);
			TestEqual(TEXT("4 wheel setups configured"), Movement->WheelSetups.Num(), 4);
			TestEqual(TEXT("8 forward gears configured"), Movement->TransmissionSetup.ForwardGearRatios.Num(), 8);
			TestEqual(TEXT("Ackermann steering configured"), Movement->SteeringSetup.SteeringType, ESteeringType::Ackermann);
			TestTrue(TEXT("Downforce coefficient configured"), Movement->DownforceCoefficient > 2.0f);

			TestTrue(TEXT("Wheel 0 is Front"), Movement->WheelSetups[0].WheelClass == UApexFormulaFrontWheel::StaticClass());
			TestTrue(TEXT("Wheel 1 is Front"), Movement->WheelSetups[1].WheelClass == UApexFormulaFrontWheel::StaticClass());
			TestTrue(TEXT("Wheel 2 is Rear"), Movement->WheelSetups[2].WheelClass == UApexFormulaRearWheel::StaticClass());
			TestTrue(TEXT("Wheel 3 is Rear"), Movement->WheelSetups[3].WheelClass == UApexFormulaRearWheel::StaticClass());

			Movement->SetBrakeBias(0.75f);
			TestEqual(TEXT("Brake bias clamped to upper limit 0.64"), Movement->GetBrakeBias(), 0.64f);
			Movement->SetBrakeBias(0.30f);
			TestEqual(TEXT("Brake bias clamped to lower limit 0.48"), Movement->GetBrakeBias(), 0.48f);

			Movement->SetDRSEnabled(true);
			TestFalse(TEXT("DRS cannot engage while stationary"), Movement->IsDRSEnabled());
		}

		TestEqual(TEXT("Initial camera mode is TCam"), Vehicle->GetCameraMode(), EApexCameraMode::TCam);
		Vehicle->CycleCameraMode();
		TestEqual(TEXT("Second camera mode is Cockpit"), Vehicle->GetCameraMode(), EApexCameraMode::Cockpit);
		Vehicle->CycleCameraMode();
		TestEqual(TEXT("Third camera mode is Chase"), Vehicle->GetCameraMode(), EApexCameraMode::Chase);
		Vehicle->CycleCameraMode();
		TestEqual(TEXT("Fourth camera mode is Nose"), Vehicle->GetCameraMode(), EApexCameraMode::Nose);
		Vehicle->CycleCameraMode();
		TestEqual(TEXT("Camera mode wraps back to TCam"), Vehicle->GetCameraMode(), EApexCameraMode::TCam);
	}

	WorldWrapper.DestroyTestWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FApexVehiclePhysicsSimTest,
	"ApexVelocity.Vehicle.PhysicsSimulation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FApexVehiclePhysicsSimTest::RunTest(const FString& Parameters)
{
	USkeletalMesh* FormulaMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/ApexVelocity/Vehicles/SKM_ApexFormulaCar.SKM_ApexFormulaCar"));
	TestNotNull(TEXT("Loaded SKM_ApexFormulaCar"), FormulaMesh);
	if (!FormulaMesh)
	{
		return false;
	}

	UPhysicsAsset* PhysAsset = EnsureFormulaPhysicsAsset(FormulaMesh);
	TestNotNull(TEXT("PA_ApexFormulaCar created/loaded"), PhysAsset);

	const FReferenceSkeleton& RefSkel = FormulaMesh->GetRefSkeleton();
	for (int32 BoneIdx = 0; BoneIdx < RefSkel.GetNum(); ++BoneIdx)
	{
		const FName BoneName = RefSkel.GetBoneName(BoneIdx);
		const FMatrix BoneMat = FormulaMesh->GetComposedRefPoseMatrix(BoneName);
		AddInfo(FString::Printf(TEXT("Bone[%d] %s Pos=%s Rot=%s"), BoneIdx, *BoneName.ToString(), *BoneMat.GetOrigin().ToString(), *BoneMat.Rotator().ToString()));
	}

	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Physics TestWorld created"), WorldWrapper.CreateTestWorld(EWorldType::Game));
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

	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	AStaticMeshActor* FloorActor = TestWorld->SpawnActor<AStaticMeshActor>(FVector(150000.0f, 0.0f, -50.0f), FRotator::ZeroRotator);
	if (FloorActor && CubeMesh)
	{
		UStaticMeshComponent* FloorMeshComp = FloorActor->GetStaticMeshComponent();
		FloorMeshComp->SetMobility(EComponentMobility::Movable);
		FloorMeshComp->SetStaticMesh(CubeMesh);
		FloorActor->SetActorScale3D(FVector(4000.0f, 2000.0f, 1.0f));
		FloorMeshComp->SetCollisionProfileName(TEXT("BlockAll"));
		FloorMeshComp->SetMobility(EComponentMobility::Static);
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AApexFormulaVehicle* Vehicle = TestWorld->SpawnActor<AApexFormulaVehicle>(FVector(0.0f, 0.0f, 15.0f), FRotator::ZeroRotator, SpawnParams);
	TestNotNull(TEXT("Spawned Formula vehicle for physics test"), Vehicle);

	if (Vehicle)
	{
		Vehicle->GetMesh()->SetSkeletalMesh(FormulaMesh);
		UApexVehicleMovementComponent* Movement = Vehicle->GetApexMovement();
		Movement->RecreatePhysicsState();
		Movement->SetRequiresControllerForInputs(false);
		Movement->SetTargetGear(1, true);
		Movement->SetThrottleInput(1.0f);

		TestTrue(TEXT("CanCreateVehicle is true with SkeletalMesh + PhysicsAsset"), Movement->CanCreateVehicle());
		TestTrue(TEXT("HasValidPhysicsState is true"), Movement->HasValidPhysicsState());
		TestEqual(TEXT("Chaos created 4 simulated wheels"), Movement->GetNumWheels(), 4);

		constexpr float FixedDt = 1.0f / 60.0f;
		for (int32 Step = 0; Step < 120; ++Step)
		{
			Movement->SetThrottleInput(1.0f);
			WorldWrapper.TickTestWorld(FixedDt);
			if (Step == 6 || Step == 10 || Step == 30 || Step == 60 || Step == 119)
			{
				const FWheelStatus& W0 = Movement->GetWheelState(0);
				const FWheelStatus& W1 = Movement->GetWheelState(1);
				const FWheelStatus& W2 = Movement->GetWheelState(2);
				const FWheelStatus& W3 = Movement->GetWheelState(3);
				const FRotator Rot = Vehicle->GetActorRotation();
				const FVector WorldCOM = Vehicle->GetMesh()->GetBodyInstance() ? Vehicle->GetMesh()->GetBodyInstance()->GetCOMPosition() : FVector::ZeroVector;
				AddInfo(FString::Printf(TEXT("Step %d: Pos=%s Rot=(P=%.2f,Y=%.2f,R=%.2f) COM=%s SpeedKMH=%.2f RPM=%.0f Spr=(%.0f,%.0f,%.0f,%.0f) W0Slip=%.3f W2Slip=%.3f W0Hit=%s W1Hit=%s"),
					Step, *Vehicle->GetActorLocation().ToString(), Rot.Pitch, Rot.Yaw, Rot.Roll, *WorldCOM.ToString(),
					Movement->GetSpeedKMH(), Movement->GetEngineRotationSpeed(),
					W0.SpringForce, W1.SpringForce, W2.SpringForce, W3.SpringForce,
					W0.SlipAngle, W2.SlipAngle, *W0.HitLocation.ToString(), *W1.HitLocation.ToString()));
			}
		}

		const float ForwardX = Vehicle->GetActorLocation().X;
		const float SpeedKMH = Movement->GetSpeedKMH();
		const float RPM = Movement->GetEngineRotationSpeed();

		AddInfo(FString::Printf(TEXT("After 2.0s full throttle: ForwardX=%.1f cm, Speed=%.1f km/h, RPM=%.0f, Gear=%d"),
			ForwardX, SpeedKMH, RPM, Movement->GetCurrentGear()));

		TestTrue(TEXT("Vehicle accelerated strongly (> 1500 cm in 2s)"), ForwardX > 1500.0f);
		TestTrue(TEXT("Vehicle reached > 72 km/h"), SpeedKMH > 72.0f);
		TestTrue(TEXT("Engine RPM spun above idle"), RPM > 4000.0f);

		// Test left steering response (-0.5 left steer for 0.5s)
		const float YawBeforeLeft = Vehicle->GetActorRotation().Yaw;
		UApexVehicleVisualsComponent* LeftVisuals = Vehicle->GetVehicleVisualsComponent();
		float PrevWheelSpinDeg = LeftVisuals ? LeftVisuals->GetWheelSpinAngleDeg(0) : 0.0f;
		bool bFrontLeftWheelSpun = false;
		for (int32 Step = 0; Step < 30; ++Step)
		{
			Movement->SetThrottleInput(0.5f);
			Movement->SetSteeringInput(-0.5f);
			WorldWrapper.TickTestWorld(FixedDt);
			if (LeftVisuals)
			{
				const float CurSpinDeg = LeftVisuals->GetWheelSpinAngleDeg(0);
				if (FMath::Abs(CurSpinDeg - PrevWheelSpinDeg) > 1.0f)
				{
					bFrontLeftWheelSpun = true;
				}
				PrevWheelSpinDeg = CurSpinDeg;
			}
		}
		const float YawAfterLeft = Vehicle->GetActorRotation().Yaw;
		TestTrue(TEXT("Vehicle turned left under negative steering input"), YawAfterLeft < YawBeforeLeft - 1.0f);
		if (LeftVisuals)
		{
			TestTrue(TEXT("Front left tyre rotated from rolling spin"), bFrontLeftWheelSpun);
			TestTrue(TEXT("Front tyres turned left with steering input"), LeftVisuals->GetWheelSteerAngleDeg(0) < -2.0f && LeftVisuals->GetWheelSteerAngleDeg(1) < -2.0f);
			TestTrue(TEXT("Rear tyres did not steer"), FMath::IsNearlyZero(LeftVisuals->GetWheelSteerAngleDeg(2), 0.1f));
			TestTrue(TEXT("Cockpit steering wheel turned left"), LeftVisuals->GetSteeringWheelRollDeg() < -10.0f);
		}

		// Test right steering response (+0.5 right steer for 0.75s)
		const float YawBeforeSteer = Vehicle->GetActorRotation().Yaw;
		for (int32 Step = 0; Step < 45; ++Step)
		{
			Movement->SetThrottleInput(0.5f);
			Movement->SetSteeringInput(0.5f);
			WorldWrapper.TickTestWorld(FixedDt);
		}
		const float YawAfterSteer = Vehicle->GetActorRotation().Yaw;
		TestTrue(TEXT("Vehicle turned right under positive steering input"), YawAfterSteer > YawBeforeSteer + 1.0f);
		if (const UApexVehicleVisualsComponent* Visuals = Vehicle->GetVehicleVisualsComponent())
		{
			TestTrue(TEXT("Front tyres turned right with steering input"), Visuals->GetWheelSteerAngleDeg(0) > 2.0f && Visuals->GetWheelSteerAngleDeg(1) > 2.0f);
			TestTrue(TEXT("Cockpit steering wheel turned right"), Visuals->GetSteeringWheelRollDeg() > 10.0f);
		}

		// Test braking deceleration (full brake for 0.75s)
		const float SpeedBeforeBrake = Movement->GetSpeedKMH();
		Movement->SetSteeringInput(0.0f);
		Movement->SetThrottleInput(0.0f);
		for (int32 Step = 0; Step < 45; ++Step)
		{
			Movement->SetBrakeInput(1.0f);
			WorldWrapper.TickTestWorld(FixedDt);
		}
		const float SpeedAfterBrake = Movement->GetSpeedKMH();
		AddInfo(FString::Printf(TEXT("Steer Yaw: %.2f -> %.2f deg | Brake Speed: %.1f -> %.1f km/h"),
			YawBeforeSteer, YawAfterSteer, SpeedBeforeBrake, SpeedAfterBrake));
		TestTrue(TEXT("Braking significantly reduced vehicle speed"), SpeedAfterBrake < SpeedBeforeBrake * 0.5f);

		// Verify live telemetry struct
		const FApexVehicleTelemetry Telemetry = Movement->GetVehicleTelemetry();
		TestEqual(TEXT("Telemetry gear matches movement gear"), Telemetry.CurrentGear, Movement->GetCurrentGear());

		// Verify realistic Formula 1 acceleration envelope & electronic/aero top-speed limit (<= 336 km/h DRS closed)
		Movement->SetBrakeInput(0.0f);
		Movement->SetSteeringInput(0.0f);
		Movement->SetDRSEnabled(false);
		float PeakSpeedDRSClosed = 0.0f;
		for (int32 Step = 0; Step < 960; ++Step) // 16.0s straight-line pull
		{
			Movement->SetThrottleInput(1.0f);
			WorldWrapper.TickTestWorld(FixedDt);
			const float CurSpd = Movement->GetSpeedKMH();
			PeakSpeedDRSClosed = FMath::Max(PeakSpeedDRSClosed, CurSpd);
			if (Step == 180 || Step == 360 || Step == 600 || Step == 959)
			{
				AddInfo(FString::Printf(TEXT("Straight %.1fs: Speed=%.1f km/h, Gear=%d, RPM=%.0f"),
					(Step + 1) * FixedDt, CurSpd, Movement->GetCurrentGear(), Movement->GetEngineRotationSpeed()));
			}
		}
		TestTrue(TEXT("Realistic F1 top speed reached (> 260 km/h)"), PeakSpeedDRSClosed > 260.0f);
		TestTrue(TEXT("DRS-closed speed cap enforced (<= 338 km/h)"), PeakSpeedDRSClosed <= 338.0f);

		// Verify all 10 real F1 team liveries & logo decals apply cleanly
		if (UApexVehicleVisualsComponent* Visuals = Vehicle->GetVehicleVisualsComponent())
		{
			for (int32 TeamIdx = 0; TeamIdx < 10; ++TeamIdx)
			{
				Vehicle->SetReplicatedTeamLivery(TeamIdx);
				TestEqual(TEXT("Replicated team livery index matches"), Visuals->GetTeamLiveryIndex(), TeamIdx);
			}
		}

		// Verify post-collision / flip auto-recovery keeps car upright, awake & controls responsive
		Vehicle->SetActorRotation(FRotator(0.0f, 0.0f, 165.0f)); // Inverted flip
		Movement->SetTargetGear(0, true); // Simulate stalled Neutral
		for (int32 Step = 0; Step < 36; ++Step) // 0.6s > 0.35s watchdog
		{
			Movement->SetThrottleInput(1.0f);
			WorldWrapper.TickTestWorld(FixedDt);
		}
		TestTrue(TEXT("Auto-righting watchdog leveled car upright after flip"), Vehicle->GetActorUpVector().Z > 0.85f);
		TestTrue(TEXT("Transmission recovered out of Neutral after hit/flip"), Movement->GetCurrentGear() >= 1);

		// Verify lateral barrier wall-glance strips inward speed and keeps forward slide momentum
		Vehicle->GetMesh()->SetPhysicsLinearVelocity(FVector(5000.0f, -2000.0f, 0.0f));
		FHitResult WallHit;
		Vehicle->NotifyHit(Vehicle->GetMesh(), FloorActor, FloorActor->GetStaticMeshComponent(), true,
			Vehicle->GetActorLocation(), FVector(0.0f, 1.0f, 0.0f), FVector::ZeroVector, WallHit);
		const FVector PostHitVel = Vehicle->GetMesh()->GetPhysicsLinearVelocity();
		TestTrue(TEXT("Wall glance stripped inward velocity and pushed outward"), PostHitVel.Y > 50.0f);
		TestTrue(TEXT("Wall glance preserved forward tangent momentum"), PostHitVel.X > 3500.0f);

		// Verify off-track / barrier-breach auto-recovery snaps car back to nearest track centerline
		AApexTrackSpline* Track = TestWorld->SpawnActor<AApexTrackSpline>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
		TestNotNull(TEXT("Spawned AApexTrackSpline for containment test"), Track);
		if (Track)
		{
			const float BreachY = Track->GetBarrierHalfWidthCm() + 180.0f;
			Vehicle->SetActorLocationAndRotation(FVector(12000.0f, BreachY, 20.0f), FRotator(0.0f, 45.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
			// Advance past 0.75s flip recovery cooldown, then verify immediate containment snap
			for (int32 Step = 0; Step < 55; ++Step)
			{
				WorldWrapper.TickTestWorld(FixedDt);
			}
			const float RecoveredLat = FMath::Abs(Track->GetSignedLateralOffset(Vehicle->GetActorLocation()));
			AddInfo(FString::Printf(TEXT("Track-loss recovery: BreachY=%.1f cm -> RecoveredLat=%.1f cm (BarrierHalf=%.1f cm)"),
				BreachY, RecoveredLat, Track->GetBarrierHalfWidthCm()));
			TestTrue(TEXT("Escaped car recovered cleanly back onto track centerline"), RecoveredLat < Track->GetTrackWidthCm() * 0.5f);
			TestTrue(TEXT("Recovered car is upright"), Vehicle->GetActorUpVector().Z > 0.90f);
		}
	}

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(false);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
