#include "Racing/ApexTrackLimitsComponent.h"
#include "ApexVelocity.h"
#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Track/ApexLapTimingComponent.h"
#include "Track/ApexTrackSpline.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"

UApexTrackLimitsComponent::UApexTrackLimitsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UApexTrackLimitsComponent::BeginPlay()
{
	Super::BeginPlay();
	AutoDiscoverTrackSpline();
}

void UApexTrackLimitsComponent::SetTrackSpline(AApexTrackSpline* InTrackSpline)
{
	TrackSpline = InTrackSpline;
}

void UApexTrackLimitsComponent::AutoDiscoverTrackSpline()
{
	if (TrackSpline)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AApexTrackSpline> It(World); It; ++It)
		{
			TrackSpline = *It;
			break;
		}
	}
}

void UApexTrackLimitsComponent::ResetTrackLimitsState()
{
	bIsOffTrack = false;
	bViolationRecordedForExcursion = false;
	OnTrackRecoveryTimer = 0.0f;
	WarningCount = 0;
	AccumulatedPenaltySeconds = 0.0f;
}

void UApexTrackLimitsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority())
	{
		return;
	}

	if (!TrackSpline)
	{
		AutoDiscoverTrackSpline();
		if (!TrackSpline)
		{
			return;
		}
	}

	bool bRaceActive = true;
	if (const UWorld* World = GetWorld())
	{
		if (const AApexGameStateBase* GS = World->GetGameState<AApexGameStateBase>())
		{
			bRaceActive = (GS->GetRacePhase() == EApexRacePhase::Racing);
		}
	}

	float SpeedKMH = 0.0f;
	if (const AApexFormulaVehicle* FormulaVehicle = Cast<AApexFormulaVehicle>(OwnerActor))
	{
		if (const UApexVehicleMovementComponent* Movement = FormulaVehicle->GetApexMovement())
		{
			SpeedKMH = Movement->GetSpeedKMH();
		}
	}
	else
	{
		SpeedKMH = OwnerActor->GetVelocity().Size() * 0.036f;
	}

	EvaluateLocationAtSpeed(OwnerActor->GetActorLocation(), SpeedKMH, DeltaTime, bRaceActive);
}

void UApexTrackLimitsComponent::EvaluateLocationAtSpeed(const FVector& WorldLocation, float SpeedKMH, float DeltaTime, bool bRaceActive)
{
	if (!TrackSpline || !bRaceActive)
	{
		bIsOffTrack = false;
		bViolationRecordedForExcursion = false;
		OnTrackRecoveryTimer = 0.0f;
		return;
	}

	const bool bWithinLimits = TrackSpline->IsWithinTrackLimits(WorldLocation, ExtraToleranceCm);
	if (!bWithinLimits && SpeedKMH >= MinimumSpeedKMH)
	{
		bIsOffTrack = true;
		OnTrackRecoveryTimer = 0.0f;
		if (!bViolationRecordedForExcursion)
		{
			bViolationRecordedForExcursion = true;
			RegisterExcursionViolation();
		}
	}
	else if (bWithinLimits)
	{
		bIsOffTrack = false;
		if (bViolationRecordedForExcursion)
		{
			OnTrackRecoveryTimer += FMath::Max(0.0f, DeltaTime);
			if (OnTrackRecoveryTimer >= ReentryRearmSeconds)
			{
				bViolationRecordedForExcursion = false;
				OnTrackRecoveryTimer = 0.0f;
			}
		}
	}
}

void UApexTrackLimitsComponent::RegisterExcursionViolation()
{
	++WarningCount;

	AActor* OwnerActor = GetOwner();
	UApexLapTimingComponent* TimingComp = OwnerActor ? OwnerActor->FindComponentByClass<UApexLapTimingComponent>() : nullptr;
	if (TimingComp)
	{
		TimingComp->InvalidateCurrentLap();
	}

	const int32 ActiveLap = TimingComp ? TimingComp->GetCurrentLap() : 0;
	const bool bIssueTimePenalty =
		(WarningCount > MaxFreeWarnings) &&
		(((WarningCount - MaxFreeWarnings - 1) % FMath::Max(1, WarningsPerPenaltyAfterMax)) == 0);

	float AddedPenalty = 0.0f;
	EApexPenaltyType ActionType = EApexPenaltyType::Warning;

	if (bIssueTimePenalty)
	{
		AddedPenalty = PenaltySecondsPerOffense;
		AccumulatedPenaltySeconds += AddedPenalty;
		ActionType = EApexPenaltyType::TimePenalty;
	}

	if (const APawn* OwnerPawn = Cast<APawn>(OwnerActor))
	{
		if (AApexPlayerState* ApexPS = OwnerPawn->GetPlayerState<AApexPlayerState>())
		{
			ApexPS->RecordTrackLimitInfraction(
				WarningCount,
				AddedPenalty,
				ActiveLap,
				bIssueTimePenalty ? TEXT("Track Limits Time Penalty") : TEXT("Track Limits Warning"));
		}
	}

	UE_LOG(LogApexVelocity, Log, TEXT("%s track limits violation #%d (AddedPenalty: %.1fs, TotalPenalty: %.1fs)."),
		OwnerActor ? *OwnerActor->GetName() : TEXT("Vehicle"),
		WarningCount,
		AddedPenalty,
		AccumulatedPenaltySeconds);

	OnStewardAction.Broadcast(ActionType, WarningCount, AddedPenalty);
}
