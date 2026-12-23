#include "AI/ApexAIController.h"
#include "AI/ApexRacingLineSolver.h"
#include "ApexVelocity.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SplineComponent.h"
#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Track/ApexLapTimingComponent.h"
#include "Track/ApexTrackManager.h"
#include "Track/ApexTrackSpline.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"

namespace
{
	constexpr float AICmPerSecToKMH = 0.036f;
	constexpr float AIMaxSafeTrafficScanMeters = 45.0f;
	constexpr float AIDefenseLookaheadMeters = 24.0f;
	constexpr float AISideBySideThresholdMeters = 5.5f;
	constexpr float AIOvertakeTriggerMeters = 32.0f;
	constexpr float AIOvertakeLaneClearanceCm = 360.0f;
	constexpr float AIBlockedSpacingMeters = 19.0f;
	constexpr float AIEmergencySpacingMeters = 10.5f;
}

AApexAIController::AApexAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	bWantsPlayerState = true;
	DifficultyConfig = FApexAIDifficultyConfig::ForDifficulty(Difficulty);
}

void AApexAIController::BeginPlay()
{
	Super::BeginPlay();
	EnsureCircuitReferences();
	if (!PendingDriverName.IsEmpty() && PlayerState)
	{
		PlayerState->SetPlayerName(PendingDriverName);
	}
}

void AApexAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	ResetAIState();
	EnsureCircuitReferences();
	ApplyDifficultyAssists();

	if (!PendingDriverName.IsEmpty() && PlayerState)
	{
		PlayerState->SetPlayerName(PendingDriverName);
	}
}

void AApexAIController::SetDifficulty(EApexAIDifficulty NewDifficulty)
{
	Difficulty = NewDifficulty;
	DifficultyConfig = FApexAIDifficultyConfig::ForDifficulty(NewDifficulty);
	ApplyDifficultyAssists();
}

void AApexAIController::SetCustomDifficultyConfig(const FApexAIDifficultyConfig& InConfig)
{
	DifficultyConfig = InConfig;
	ApplyDifficultyAssists();
}

void AApexAIController::SetAIDriverName(const FString& NewDriverName)
{
	PendingDriverName = NewDriverName;
	if (PlayerState)
	{
		PlayerState->SetPlayerName(NewDriverName);
	}
}

void AApexAIController::ResetAIState()
{
	SmoothedExtraLateralCm = 0.0f;
	SmoothedSteer = 0.0f;
	StuckTimerSeconds = 0.0f;
	LastCommand = FApexAIDrivingCommand();
}

void AApexAIController::ApplyDifficultyAssists()
{
	AApexFormulaVehicle* Vehicle = Cast<AApexFormulaVehicle>(GetPawn());
	UApexVehicleMovementComponent* Movement = Vehicle ? Vehicle->GetApexMovement() : nullptr;
	if (!Movement)
	{
		return;
	}

	Movement->SetAutomaticShiftingEnabled(true);
	Movement->SetTargetGear(1, true);
	Movement->SetAllWheelsABSEnabled(DifficultyConfig.bEnableABS);
	Movement->SetAllWheelsTractionControlEnabled(DifficultyConfig.bEnableTractionControl);
}

void AApexAIController::EnsureCircuitReferences()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!TrackManager)
	{
		for (TActorIterator<AApexTrackManager> It(World); It; ++It)
		{
			TrackManager = *It;
			TrackManager->InitializeCircuit();
			break;
		}
	}

	if (TrackManager && !TrackSpline)
	{
		TrackSpline = TrackManager->GetTrackSpline();
	}

	if (!TrackSpline)
	{
		for (TActorIterator<AApexTrackSpline> It(World); It; ++It)
		{
			TrackSpline = *It;
			break;
		}
	}

	if (TrackManager && !RacingLineSolver)
	{
		RacingLineSolver = TrackManager->GetRacingLineSolver();
	}

	if (!RacingLineSolver && TrackSpline)
	{
		RacingLineSolver = NewObject<UApexRacingLineSolver>(this, TEXT("LocalRacingLineSolver"));
		RacingLineSolver->BuildFromTrackSpline(TrackSpline);
	}
}

void AApexAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AApexFormulaVehicle* Vehicle = Cast<AApexFormulaVehicle>(GetPawn());
	UApexVehicleMovementComponent* Movement = Vehicle ? Vehicle->GetApexMovement() : nullptr;
	if (!Vehicle || !Movement)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const AApexGameStateBase* GS = World ? World->GetGameState<AApexGameStateBase>() : nullptr;
	if (GS && GS->IsRaceStartLocked())
	{
		Movement->SetThrottleInput(0.0f);
		Movement->SetBrakeInput(1.0f);
		Movement->SetSteeringInput(0.0f);
		Movement->SetDRSEnabled(false);
		StuckTimerSeconds = 0.0f;
		return;
	}

	const FApexAIDrivingCommand Cmd = ComputeDrivingCommand(DeltaSeconds);

	Movement->SetThrottleInput(Cmd.Throttle);
	Movement->SetBrakeInput(Cmd.Brake);
	Movement->SetSteeringInput(Cmd.Steer);
	Movement->SetDRSEnabled(Cmd.bEnableDRS);

	// Guard against permanent barrier wedging during active racing (do not trigger while braking for traffic)
	const bool bRaceActive = !GS || (GS->GetRacePhase() == EApexRacePhase::Racing);
	const bool bWaitingOnTraffic = (Cmd.BehaviorState == EApexAIBehaviorState::Overtaking && Cmd.TargetSpeedKMH < 25.0f);
	if (bRaceActive && !bWaitingOnTraffic && Movement->GetSpeedKMH() < 6.0f)
	{
		StuckTimerSeconds += DeltaSeconds;
		if (StuckTimerSeconds >= 3.5f)
		{
			RecoverStuckVehicle();
			StuckTimerSeconds = 0.0f;
		}
	}
	else
	{
		StuckTimerSeconds = 0.0f;
	}
}

FApexAIDrivingCommand AApexAIController::ComputeDrivingCommand(float DeltaSeconds)
{
	EnsureCircuitReferences();

	FApexAIDrivingCommand Cmd;
	const APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn || !TrackSpline || !RacingLineSolver || !RacingLineSolver->IsBuilt())
	{
		LastCommand = Cmd;
		return Cmd;
	}

	const FVector VehicleLoc = ControlledPawn->GetActorLocation();
	const FVector VehicleFwd2D = ControlledPawn->GetActorForwardVector().GetSafeNormal2D();
	const float CurrentSpeedKMH = ControlledPawn->GetVelocity().Size() * AICmPerSecToKMH;
	const float CurrentSpeedMS = CurrentSpeedKMH / 3.6f;

	const float SelfDistCm = TrackSpline->GetDistanceAlongTrack(VehicleLoc);
	const float SelfLatCm = TrackSpline->GetSignedLateralOffset(VehicleLoc);

	const FApexRacingLineNode CurrentNode = RacingLineSolver->SampleAtDistance(SelfDistCm);
	const FApexRacingLineNode AheadNode = RacingLineSolver->SampleAtDistance(SelfDistCm + 5000.0f);

	// 1. Evaluate wheel-to-wheel racecraft: overtaking, defending, spatial room
	float DesiredExtraLatCm = 0.0f;
	float TrafficSpeedCapKMH = 400.0f;
	EApexAIBehaviorState TacticalState = EApexAIBehaviorState::RacingLine;
	EvaluateTrafficAndRacecraft(
		SelfDistCm,
		SelfLatCm,
		CurrentSpeedKMH,
		AheadNode.CurvaturePerMeter,
		DesiredExtraLatCm,
		TrafficSpeedCapKMH,
		TacticalState);

	SmoothedExtraLateralCm = (DeltaSeconds > 0.0f)
		? FMath::FInterpTo(SmoothedExtraLateralCm, DesiredExtraLatCm, DeltaSeconds, 3.2f)
		: DesiredExtraLatCm;

	// 2. Speed-reactive look-ahead pure pursuit steering along racing line + tactical offset
	const float LookAheadCm = FMath::Clamp(750.0f + CurrentSpeedMS * 46.0f, 750.0f, 3400.0f);
	const FApexRacingLineNode TargetNode = RacingLineSolver->SampleAtDistance(SelfDistCm + LookAheadCm, SmoothedExtraLateralCm);

	const FVector ToTarget2D = (TargetNode.OptimalLocation - VehicleLoc).GetSafeNormal2D();
	float HeadingErrorRad = 0.0f;
	if (!VehicleFwd2D.IsNearlyZero() && !ToTarget2D.IsNearlyZero())
	{
		const float CrossZ = FVector::CrossProduct(VehicleFwd2D, ToTarget2D).Z;
		const float DotFwd = FVector::DotProduct(VehicleFwd2D, ToTarget2D);
		HeadingErrorRad = FMath::Atan2(CrossZ, DotFwd);
	}

	const float RawSteer = FMath::Clamp(HeadingErrorRad * 1.45f, -1.0f, 1.0f);
	SmoothedSteer = (DeltaSeconds > 0.0f)
		? FMath::FInterpTo(SmoothedSteer, RawSteer, DeltaSeconds, DifficultyConfig.SteerResponsiveness)
		: RawSteer;

	// 3. Braking-zone anticipation, corner grip scaling & trail-braking
	const float BrakingDecelMS2 = 21.0f;
	const float RequiredStopDistM = (CurrentSpeedMS * CurrentSpeedMS) / (2.0f * BrakingDecelMS2);
	const float BrakeWindowCm = FMath::Clamp(
		(RequiredStopDistM + DifficultyConfig.EarlyBrakingMarginMeters + 12.0f) * 100.0f,
		1500.0f,
		16500.0f);

	const float MinUpcomingSpeedKMH = RacingLineSolver->GetMinimumUpcomingSpeedKMH(SelfDistCm, BrakeWindowCm);
	const float InstantCurveSpeedKMH = CurrentNode.TargetSpeedKMH;
	const float RawTargetSpeedKMH = FMath::Min(InstantCurveSpeedKMH, MinUpcomingSpeedKMH) * DifficultyConfig.CornerGripScale;
	const float TargetSpeedKMH = FMath::Min(
		RawTargetSpeedKMH * (DifficultyConfig.TargetSpeedScale / FMath::Max(0.4f, DifficultyConfig.CornerGripScale)),
		TrafficSpeedCapKMH);

	const float SpeedDeltaKMH = TargetSpeedKMH - CurrentSpeedKMH;
	float ThrottleOut = 0.0f;
	float BrakeOut = 0.0f;

	if (SpeedDeltaKMH >= -2.5f)
	{
		// Scale throttle smoothly near target speed and feather slightly under heavy steering lock
		const float AccelRatio = FMath::Clamp((SpeedDeltaKMH + 16.0f) / 28.0f, 0.0f, 1.0f);
		const float CornerFeather = FMath::Lerp(1.0f, 0.72f, FMath::Clamp((FMath::Abs(SmoothedSteer) - 0.45f) * 1.8f, 0.0f, 1.0f));
		ThrottleOut = AccelRatio * DifficultyConfig.MaxThrottleScale * CornerFeather;
	}
	else
	{
		// Trail-braking: bleed brake pressure cleanly as steering angle builds toward apex
		const float RawBrake = FMath::Clamp((-SpeedDeltaKMH - 2.5f) / 26.0f, 0.0f, 1.0f);
		const float TrailBrakeCap = FMath::Lerp(1.0f, 0.48f, FMath::Clamp(FMath::Abs(SmoothedSteer), 0.0f, 1.0f));
		BrakeOut = FMath::Min(RawBrake, TrailBrakeCap);
	}

	// 4. Straight-line DRS activation when well clear of corners & not braking
	const bool bEnableDRS =
		(CurrentSpeedKMH >= 105.0f) &&
		(BrakeOut <= 0.01f) &&
		(FMath::Abs(CurrentNode.CurvaturePerMeter) < 0.008f) &&
		(MinUpcomingSpeedKMH > CurrentSpeedKMH + 8.0f);

	Cmd.Throttle = ThrottleOut;
	Cmd.Brake = BrakeOut;
	Cmd.Steer = SmoothedSteer;
	Cmd.bEnableDRS = bEnableDRS;
	Cmd.TargetSpeedKMH = TargetSpeedKMH;
	Cmd.TargetLateralOffsetCm = TargetNode.OptimalLateralOffsetCm;
	Cmd.BehaviorState = TacticalState;

	LastCommand = Cmd;
	return Cmd;
}

void AApexAIController::EvaluateTrafficAndRacecraft(
	float SelfDistanceCm,
	float SelfLateralCm,
	float SelfSpeedKMH,
	float UpcomingCurvature,
	float& OutDesiredExtraLateralCm,
	float& OutTrafficSpeedCapKMH,
	EApexAIBehaviorState& OutBehaviorState) const
{
	OutDesiredExtraLateralCm = 0.0f;
	OutTrafficSpeedCapKMH = 400.0f;
	OutBehaviorState = EApexAIBehaviorState::RacingLine;

	const UWorld* World = GetWorld();
	const APawn* SelfPawn = GetPawn();
	if (!World || !SelfPawn || !TrackSpline || !RacingLineSolver)
	{
		return;
	}

	const float TrackLengthCm = RacingLineSolver->GetTrackLengthCm();
	const float HalfLenCm = TrackLengthCm * 0.5f;
	const float MaxHalfWidthCm = RacingLineSolver->GetMaxUsableHalfWidthCm();
	const FApexRacingLineNode SelfLineNode = RacingLineSolver->SampleAtDistance(SelfDistanceCm);

	float ClosestAheadMeters = AIMaxSafeTrafficScanMeters;
	float ClosestBehindMeters = -AIDefenseLookaheadMeters;
	const APawn* AheadCar = nullptr;
	float AheadCarLatCm = 0.0f;
	float AheadCarSpeedKMH = 0.0f;
	bool bHasFastChaserBehind = false;

	for (TActorIterator<APawn> It(const_cast<UWorld*>(World)); It; ++It)
	{
		const APawn* OtherPawn = *It;
		if (!OtherPawn || OtherPawn == SelfPawn || !OtherPawn->FindComponentByClass<UApexLapTimingComponent>())
		{
			continue;
		}

		const FVector OtherLoc = OtherPawn->GetActorLocation();
		const float OtherDistCm = TrackSpline->GetDistanceAlongTrack(OtherLoc);
		const float OtherLatCm = TrackSpline->GetSignedLateralOffset(OtherLoc);
		const float OtherSpeedKMH = OtherPawn->GetVelocity().Size() * AICmPerSecToKMH;

		// Shortest signed longitudinal separation on closed loop (+ = Other is ahead)
		float DeltaCm = OtherDistCm - SelfDistanceCm;
		if (DeltaCm > HalfLenCm)
		{
			DeltaCm -= TrackLengthCm;
		}
		else if (DeltaCm < -HalfLenCm)
		{
			DeltaCm += TrackLengthCm;
		}

		const float DeltaMeters = DeltaCm * 0.01f;
		const float LatDiffMeters = FMath::Abs(OtherLatCm - SelfLateralCm) * 0.01f;

		// Side-by-side spatial awareness: immediately preserve wheel-to-wheel room
		if (FMath::Abs(DeltaMeters) < AISideBySideThresholdMeters && LatDiffMeters < 3.6f)
		{
			const float SafeDirection = (SelfLateralCm >= OtherLatCm) ? 1.0f : -1.0f;
			const float DesiredWorldLatCm = FMath::Clamp(OtherLatCm + SafeDirection * 310.0f, -MaxHalfWidthCm, MaxHalfWidthCm);
			OutDesiredExtraLateralCm = DesiredWorldLatCm - SelfLineNode.OptimalLateralOffsetCm;
			OutBehaviorState = EApexAIBehaviorState::Overtaking;
			return;
		}

		if (DeltaMeters > 0.0f && DeltaMeters < ClosestAheadMeters)
		{
			ClosestAheadMeters = DeltaMeters;
			AheadCar = OtherPawn;
			AheadCarLatCm = OtherLatCm;
			AheadCarSpeedKMH = OtherSpeedKMH;
		}
		else if (DeltaMeters < -2.5f && DeltaMeters > ClosestBehindMeters)
		{
			ClosestBehindMeters = DeltaMeters;
			if (OtherSpeedKMH > SelfSpeedKMH + 3.0f)
			{
				bHasFastChaserBehind = true;
			}
		}
	}

	// Standing-start lane discipline: stay cleanly in your own grid column until Start/Finish,
	// steering around a car only if it directly occupies your physical column ahead.
	const UApexLapTimingComponent* SelfTiming = SelfPawn->FindComponentByClass<UApexLapTimingComponent>();
	if (SelfTiming && SelfTiming->GetCurrentLap() == 0)
	{
		if (AheadCar && ClosestAheadMeters < 22.0f && FMath::Abs(AheadCarLatCm - SelfLateralCm) < 260.0f)
		{
			const float RightSpace = MaxHalfWidthCm - AheadCarLatCm;
			const float LeftSpace = AheadCarLatCm + MaxHalfWidthCm;
			const float PassSign = (RightSpace >= LeftSpace) ? 1.0f : -1.0f;
			const float DesiredWorldLatCm = FMath::Clamp(
				AheadCarLatCm + PassSign * AIOvertakeLaneClearanceCm,
				-MaxHalfWidthCm,
				MaxHalfWidthCm);
			OutDesiredExtraLateralCm = DesiredWorldLatCm - SelfLineNode.OptimalLateralOffsetCm;
			OutBehaviorState = EApexAIBehaviorState::Overtaking;
		}
		else
		{
			OutDesiredExtraLateralCm = FMath::Clamp(SelfLateralCm, -MaxHalfWidthCm, MaxHalfWidthCm) - SelfLineNode.OptimalLateralOffsetCm;
			OutBehaviorState = EApexAIBehaviorState::RacingLine;
		}
		return;
	}

	// Overtaking & forward longitudinal spacing
	if (AheadCar && ClosestAheadMeters < AIOvertakeTriggerMeters)
	{
		const float TargetDeltaLatCm = FMath::Abs(AheadCarLatCm - SelfLineNode.OptimalLateralOffsetCm);
		const bool bBlockingOurLine = TargetDeltaLatCm < 290.0f;

		if (bBlockingOurLine)
		{
			const bool bShouldAttack = (SelfSpeedKMH >= AheadCarSpeedKMH - 10.0f) && (DifficultyConfig.OvertakeAggression >= 0.20f);
			if (bShouldAttack)
			{
				const float RightSpace = MaxHalfWidthCm - AheadCarLatCm;
				const float LeftSpace = AheadCarLatCm + MaxHalfWidthCm;
				const float PassSign = (RightSpace >= LeftSpace) ? 1.0f : -1.0f;
				const float DesiredWorldLatCm = FMath::Clamp(
					AheadCarLatCm + PassSign * AIOvertakeLaneClearanceCm,
					-MaxHalfWidthCm,
					MaxHalfWidthCm);
				OutDesiredExtraLateralCm = DesiredWorldLatCm - SelfLineNode.OptimalLateralOffsetCm;
				OutBehaviorState = EApexAIBehaviorState::Overtaking;
			}

			// If car physically sits directly in front of our nose, match speed cleanly to prevent punting
			const float CurrentLateralGapCm = FMath::Abs(AheadCarLatCm - SelfLateralCm);
			if (ClosestAheadMeters < AIBlockedSpacingMeters && CurrentLateralGapCm < 245.0f)
			{
				const float Alpha = FMath::Clamp(
					(ClosestAheadMeters - AIEmergencySpacingMeters) / (AIBlockedSpacingMeters - AIEmergencySpacingMeters),
					0.0f,
					1.0f);
				OutTrafficSpeedCapKMH = FMath::Lerp(FMath::Max(25.0f, AheadCarSpeedKMH * 0.78f), AheadCarSpeedKMH + 15.0f, Alpha);
			}
			return;
		}
	}

	// Defending inside line against a fast-closing car behind
	if (bHasFastChaserBehind && DifficultyConfig.DefenseAwareness >= 0.25f)
	{
		const float InsideSign = (UpcomingCurvature >= 0.0f) ? 1.0f : -1.0f;
		const float DefenseWorldLatCm = FMath::Clamp(
			InsideSign * MaxHalfWidthCm * 0.68f * DifficultyConfig.DefenseAwareness,
			-MaxHalfWidthCm,
			MaxHalfWidthCm);
		OutDesiredExtraLateralCm = DefenseWorldLatCm - SelfLineNode.OptimalLateralOffsetCm;
		OutBehaviorState = EApexAIBehaviorState::Defending;
	}
}

void AApexAIController::RecoverStuckVehicle()
{
	AApexFormulaVehicle* Vehicle = Cast<AApexFormulaVehicle>(GetPawn());
	if (!Vehicle || !TrackSpline)
	{
		return;
	}

	const float DistCm = TrackSpline->GetDistanceAlongTrack(Vehicle->GetActorLocation());
	const USplineComponent* Spline = TrackSpline->GetTrackSpline();
	if (!Spline)
	{
		return;
	}

	const FVector TrackLoc = Spline->GetLocationAtDistanceAlongSpline(DistCm, ESplineCoordinateSpace::World);
	const FVector TrackFwd = Spline->GetDirectionAtDistanceAlongSpline(DistCm, ESplineCoordinateSpace::World).GetSafeNormal();
	const FVector TrackUp = Spline->GetUpVectorAtDistanceAlongSpline(DistCm, ESplineCoordinateSpace::World).GetSafeNormal();
	const FRotator TrackRot = FRotationMatrix::MakeFromXZ(TrackFwd, TrackUp).Rotator();

	const float PreSpeedKMH = Vehicle->GetApexMovement() ? Vehicle->GetApexMovement()->GetSpeedKMH() : 0.0f;
	const int32 PreGear = Vehicle->GetApexMovement() ? Vehicle->GetApexMovement()->GetCurrentGear() : 0;
	const float PreRPM = Vehicle->GetApexMovement() ? Vehicle->GetApexMovement()->GetEngineRotationSpeed() : 0.0f;
	const FVector PreLoc = Vehicle->GetActorLocation();

	if (UApexVehicleMovementComponent* Movement = Vehicle->GetApexMovement())
	{
		Movement->StopMovementImmediately();
		Movement->SetDRSEnabled(false);
		Movement->SetTargetGear(1, true);
	}

	Vehicle->SetActorLocationAndRotation(
		TrackLoc + TrackUp * 35.0f,
		TrackRot,
		false,
		nullptr,
		ETeleportType::TeleportPhysics);

	if (USkeletalMeshComponent* MeshComp = Vehicle->GetMesh())
	{
		MeshComp->SetPhysicsLinearVelocity(FVector::ZeroVector);
		MeshComp->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	}

	UE_LOG(LogApexVelocity, Log, TEXT("AI %s recovered onto track centerline at dist %.1f m (PreLoc=%s, PreSpeed=%.1f km/h, PreGear=%d, PreRPM=%.0f, Thr=%.2f, Steer=%.2f, State=%d)."),
		*GetName(), DistCm * 0.01f, *PreLoc.ToString(), PreSpeedKMH, PreGear, PreRPM, LastCommand.Throttle, LastCommand.Steer, static_cast<int32>(LastCommand.BehaviorState));
}
