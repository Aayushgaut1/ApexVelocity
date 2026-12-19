#include "Core/ApexGameModeBase.h"
#include "ApexVelocity.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerController.h"
#include "Core/ApexPlayerState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Racing/ApexTrackLimitsComponent.h"
#include "Track/ApexLapTimingComponent.h"
#include "Track/ApexTrackManager.h"
#include "Track/ApexTrackSpline.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"

AApexGameModeBase::AApexGameModeBase()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	GameStateClass = AApexGameStateBase::StaticClass();
	PlayerControllerClass = AApexPlayerController::StaticClass();
	PlayerStateClass = AApexPlayerState::StaticClass();
	DefaultPawnClass = AApexFormulaVehicle::StaticClass();
}

void AApexGameModeBase::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	const int32 OptionLaps = UGameplayStatics::GetIntOption(Options, TEXT("Laps"), TotalRaceLaps);
	TotalRaceLaps = FMath::Max(1, OptionLaps);
}

void AApexGameModeBase::StartPlay()
{
	NextGridSlotIndex = 0;
	NonPlayerFinishRecords.Reset();
	Super::StartPlay();

	FindOrInitializeTrackManager();

	if (AApexGameStateBase* GS = GetGameState<AApexGameStateBase>())
	{
		GS->SetTotalRaceLaps(TotalRaceLaps);
	}

	if (bAutoStartCountdown)
	{
		StartRaceCountdown();
	}
	else
	{
		ForceLightsOut();
	}

	UE_LOG(LogApexVelocity, Log, TEXT("ApexGameModeBase::StartPlay initialized (TotalRaceLaps=%d)."), TotalRaceLaps);
}

void AApexGameModeBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AApexGameStateBase* GS = GetGameState<AApexGameStateBase>();
	if (!GS)
	{
		return;
	}

	const EApexRacePhase CurrentPhase = GS->GetRacePhase();
	SyncVehicleLaunchLocks(GS->IsRaceStartLocked());

	if (CurrentPhase == EApexRacePhase::Countdown)
	{
		UpdateCountdown(DeltaSeconds);
	}

	const double WorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	if (GS->GetRacePhase() == EApexRacePhase::Racing)
	{
		GS->SetRaceTiming(RaceStartWorldTimeSeconds, WorldTime - RaceStartWorldTimeSeconds);
	}

	EvaluateRaceProgress(WorldTime);
}

void AApexGameModeBase::RestartPlayer(AController* NewPlayer)
{
	if (NewPlayer && NewPlayer->GetPawn() == nullptr)
	{
		if (AApexTrackManager* TrackManager = FindOrInitializeTrackManager())
		{
			const FTransform GridTransform = TrackManager->GetGridSpawnTransform(NextGridSlotIndex++);
			RestartPlayerAtTransform(NewPlayer, GridTransform);
			return;
		}
	}

	Super::RestartPlayer(NewPlayer);
}

void AApexGameModeBase::SetTotalRaceLaps(int32 NewTotalRaceLaps)
{
	TotalRaceLaps = FMath::Max(1, NewTotalRaceLaps);
	if (AApexGameStateBase* GS = GetGameState<AApexGameStateBase>())
	{
		GS->SetTotalRaceLaps(TotalRaceLaps);
	}
}

void AApexGameModeBase::StartRaceCountdown()
{
	CountdownElapsedSeconds = 0.0f;
	RaceStartWorldTimeSeconds = 0.0;
	NonPlayerFinishRecords.Reset();

	if (AApexGameStateBase* GS = GetGameState<AApexGameStateBase>())
	{
		GS->SetTotalRaceLaps(TotalRaceLaps);
		GS->SetCountdownLightsState(0, false);
		GS->SetRaceTiming(0.0, 0.0);
		GS->SetRacePhase(EApexRacePhase::Countdown);
	}

	SyncVehicleLaunchLocks(true);

	const double WorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	EvaluateRaceProgress(WorldTime);
	UE_LOG(LogApexVelocity, Log, TEXT("Race countdown initiated (%d laps)."), TotalRaceLaps);
}

void AApexGameModeBase::ForceLightsOut()
{
	TransitionToRacing();
}

void AApexGameModeBase::RestartCurrentRace()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	AApexTrackManager* TrackManager = FindOrInitializeTrackManager();
	NextGridSlotIndex = 0;

	for (TActorIterator<APawn> It(World); It; ++It)
	{
		APawn* Pawn = *It;
		if (!Pawn)
		{
			continue;
		}

		if (!Pawn->FindComponentByClass<UApexLapTimingComponent>())
		{
			continue;
		}

		if (TrackManager)
		{
			const FTransform GridTransform = TrackManager->GetGridSpawnTransform(NextGridSlotIndex++);
			Pawn->SetActorLocationAndRotation(
				GridTransform.GetLocation(),
				GridTransform.GetRotation().Rotator(),
				false,
				nullptr,
				ETeleportType::TeleportPhysics);
		}

		if (AApexFormulaVehicle* Vehicle = Cast<AApexFormulaVehicle>(Pawn))
		{
			if (UApexVehicleMovementComponent* Movement = Vehicle->GetApexMovement())
			{
				Movement->StopMovementImmediately();
				Movement->SetDRSEnabled(false);
				Movement->SetRaceStartLocked(true);
			}
			if (USkeletalMeshComponent* MeshComp = Vehicle->GetMesh())
			{
				MeshComp->SetPhysicsLinearVelocity(FVector::ZeroVector);
				MeshComp->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
			}
		}

		if (UApexLapTimingComponent* TimingComp = Pawn->FindComponentByClass<UApexLapTimingComponent>())
		{
			if (TrackManager)
			{
				TimingComp->ConfigureCheckpoints(TrackManager->GetTotalCheckpoints());
			}
			else
			{
				TimingComp->ResetTiming();
			}
		}

		if (UApexTrackLimitsComponent* LimitsComp = Pawn->FindComponentByClass<UApexTrackLimitsComponent>())
		{
			LimitsComp->ResetTrackLimitsState();
		}

		if (AApexPlayerState* ApexPS = Pawn->GetPlayerState<AApexPlayerState>())
		{
			ApexPS->ResetRaceStats();
		}
	}

	StartRaceCountdown();
}

void AApexGameModeBase::UpdateCountdown(float DeltaSeconds)
{
	AApexGameStateBase* GS = GetGameState<AApexGameStateBase>();
	if (!GS)
	{
		return;
	}

	CountdownElapsedSeconds += FMath::Max(0.0f, DeltaSeconds);

	const float Interval = FMath::Max(0.05f, CountdownLightIntervalSeconds);
	const int32 LitLights = FMath::Clamp(FMath::FloorToInt(CountdownElapsedSeconds / Interval), 0, 5);
	GS->SetCountdownLightsState(LitLights, false);

	const float LightsOutThreshold = (5.0f * Interval) + FMath::Max(0.0f, LightsOutHoldDelaySeconds);
	if (CountdownElapsedSeconds >= LightsOutThreshold)
	{
		TransitionToRacing();
	}
}

void AApexGameModeBase::TransitionToRacing()
{
	AApexGameStateBase* GS = GetGameState<AApexGameStateBase>();
	if (!GS)
	{
		return;
	}

	const double WorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	RaceStartWorldTimeSeconds = WorldTime;

	GS->SetCountdownLightsState(0, true);
	GS->SetRaceTiming(RaceStartWorldTimeSeconds, 0.0);
	GS->SetRacePhase(EApexRacePhase::Racing);

	SyncVehicleLaunchLocks(false);
	EvaluateRaceProgress(WorldTime);

	UE_LOG(LogApexVelocity, Log, TEXT("LIGHTS OUT! Race started at %.3fs."), RaceStartWorldTimeSeconds);
}

void AApexGameModeBase::EvaluateRaceProgress(double WorldTimeSeconds)
{
	UWorld* World = GetWorld();
	AApexGameStateBase* GS = GetGameState<AApexGameStateBase>();
	if (!World || !GS)
	{
		return;
	}

	AApexTrackSpline* TrackSpline = nullptr;
	for (TActorIterator<AApexTrackSpline> It(World); It; ++It)
	{
		TrackSpline = *It;
		break;
	}

	const double TrackLengthCm = TrackSpline ? static_cast<double>(TrackSpline->GetTrackLengthCm()) : 100000.0;
	const double RaceElapsed = FMath::Max(0.0, WorldTimeSeconds - RaceStartWorldTimeSeconds);

	TArray<FApexDriverStanding> UnsortedStandings;
	int32 FinishedDrivers = 0;
	double MaxSpeedMS = 30.0;

	for (TActorIterator<APawn> It(World); It; ++It)
	{
		APawn* Pawn = *It;
		if (!Pawn)
		{
			continue;
		}

		UApexLapTimingComponent* TimingComp = Pawn->FindComponentByClass<UApexLapTimingComponent>();
		if (!TimingComp)
		{
			continue;
		}

		AApexPlayerState* ApexPS = Pawn->GetPlayerState<AApexPlayerState>();
		UApexTrackLimitsComponent* LimitsComp = Pawn->FindComponentByClass<UApexTrackLimitsComponent>();

		const int32 CompletedLaps = TimingComp->GetCompletedLapsCount();
		const int32 CurrentLap = TimingComp->GetCurrentLap();
		const int32 NextCP = TimingComp->GetNextExpectedCheckpoint();
		const int32 TotalCP = FMath::Max(2, TimingComp->GetTotalCheckpoints());
		const float PenaltySeconds = ApexPS
			? ApexPS->GetTotalPenaltySeconds()
			: (LimitsComp ? LimitsComp->GetAccumulatedPenaltySeconds() : 0.0f);

		// Check race completion for this vehicle
		bool bDriverFinished = false;
		double RawFinishTime = 0.0;
		if (ApexPS)
		{
			if (!ApexPS->HasFinishedRace() && GS->GetRacePhase() == EApexRacePhase::Racing && CompletedLaps >= TotalRaceLaps)
			{
				ApexPS->MarkRaceFinished(RaceElapsed);
				UE_LOG(LogApexVelocity, Log, TEXT("%s finished %d-lap race in %.3fs (+%.1fs penalty)."),
					*ApexPS->GetPlayerName(), TotalRaceLaps, RaceElapsed, PenaltySeconds);
			}
			bDriverFinished = ApexPS->HasFinishedRace();
			RawFinishTime = ApexPS->GetFinishRaceTimeSeconds();
		}
		else
		{
			FNonPlayerFinishRecord& FinishRecord = NonPlayerFinishRecords.FindOrAdd(Pawn);
			if (!FinishRecord.bFinished && GS->GetRacePhase() == EApexRacePhase::Racing && CompletedLaps >= TotalRaceLaps)
			{
				FinishRecord.bFinished = true;
				FinishRecord.RawFinishTimeSeconds = RaceElapsed;
			}
			bDriverFinished = FinishRecord.bFinished;
			RawFinishTime = FinishRecord.RawFinishTimeSeconds;
		}

		if (bDriverFinished)
		{
			++FinishedDrivers;
		}

		// Compute monotonic spline progress across the closed-loop finish seam
		const double RawDistanceCm = TrackSpline ? static_cast<double>(TrackSpline->GetDistanceAlongTrack(Pawn->GetActorLocation())) : 0.0;
		double ProgressScore = 0.0;
		if (CurrentLap == 0)
		{
			// On the starting grid behind finish line (Distance wraps just below TrackLength)
			const double GridSignedDist = (RawDistanceCm > TrackLengthCm * 0.5)
				? (RawDistanceCm - TrackLengthCm)
				: RawDistanceCm;
			ProgressScore = GridSignedDist;
		}
		else
		{
			const int32 CompletedSectorsInLap = (NextCP == 0) ? (TotalCP - 1) : FMath::Max(0, NextCP - 1);
			double LapDistCm = RawDistanceCm;
			if (CompletedSectorsInLap == 0 && RawDistanceCm > TrackLengthCm * 0.85)
			{
				LapDistCm = 0.0;
			}
			else if (CompletedSectorsInLap == TotalCP - 1 && RawDistanceCm < TrackLengthCm * 0.15)
			{
				LapDistCm = TrackLengthCm;
			}

			ProgressScore = (static_cast<double>(CompletedLaps) * (TrackLengthCm + 1000.0)) + LapDistCm;
		}

		const double SpeedMS = FMath::Max(0.0, static_cast<double>(Pawn->GetVelocity().Size()) * 0.01);
		MaxSpeedMS = FMath::Max(MaxSpeedMS, SpeedMS);

		FApexDriverStanding Entry;
		Entry.DriverName = ApexPS ? ApexPS->GetPlayerName() : Pawn->GetName();
		if (Entry.DriverName.IsEmpty())
		{
			Entry.DriverName = Pawn->GetName();
		}
		Entry.PlayerId = ApexPS ? ApexPS->GetPlayerId() : INDEX_NONE;
		Entry.PlayerState = ApexPS;
		Entry.CurrentLap = CurrentLap;
		Entry.CompletedLaps = CompletedLaps;
		Entry.NextCheckpointIndex = NextCP;
		Entry.TrackProgressScore = ProgressScore;
		Entry.BestLapTimeSeconds = TimingComp->GetBestLapTime();
		Entry.LastLapTimeSeconds = TimingComp->GetLastLapTime();
		Entry.PenaltySeconds = PenaltySeconds;
		Entry.bFinished = bDriverFinished;
		Entry.TotalRaceTimeSeconds = bDriverFinished ? RawFinishTime : RaceElapsed;
		Entry.EffectiveRaceTimeSeconds = Entry.TotalRaceTimeSeconds + static_cast<double>(PenaltySeconds);
		UnsortedStandings.Add(Entry);
	}

	// Sort: finished vehicles first (lowest EffectiveRaceTimeSeconds wins), then active racers by TrackProgressScore descending
	UnsortedStandings.Sort([](const FApexDriverStanding& A, const FApexDriverStanding& B)
	{
		if (A.bFinished != B.bFinished)
		{
			return A.bFinished;
		}
		if (A.bFinished)
		{
			return A.EffectiveRaceTimeSeconds < B.EffectiveRaceTimeSeconds;
		}
		return A.TrackProgressScore > B.TrackProgressScore;
	});

	for (int32 Index = 0; Index < UnsortedStandings.Num(); ++Index)
	{
		FApexDriverStanding& Entry = UnsortedStandings[Index];
		Entry.Position = Index + 1;

		if (Index == 0)
		{
			Entry.GapToLeaderSeconds = 0.0;
			Entry.IntervalAheadSeconds = 0.0;
		}
		else
		{
			const FApexDriverStanding& Leader = UnsortedStandings[0];
			const FApexDriverStanding& Ahead = UnsortedStandings[Index - 1];
			if (Entry.bFinished && Leader.bFinished)
			{
				Entry.GapToLeaderSeconds = FMath::Max(0.0, Entry.EffectiveRaceTimeSeconds - Leader.EffectiveRaceTimeSeconds);
				Entry.IntervalAheadSeconds = FMath::Max(0.0, Entry.EffectiveRaceTimeSeconds - Ahead.EffectiveRaceTimeSeconds);
			}
			else
			{
				const double GapMeters = FMath::Max(0.0, (Leader.TrackProgressScore - Entry.TrackProgressScore) * 0.01);
				const double AheadMeters = FMath::Max(0.0, (Ahead.TrackProgressScore - Entry.TrackProgressScore) * 0.01);
				Entry.GapToLeaderSeconds = GapMeters / MaxSpeedMS;
				Entry.IntervalAheadSeconds = AheadMeters / MaxSpeedMS;
			}
		}

		if (Entry.PlayerState)
		{
			Entry.PlayerState->SetRacePosition(Entry.Position);
		}
	}

	GS->SetStandings(UnsortedStandings);

	if (GS->GetRacePhase() == EApexRacePhase::Racing &&
		UnsortedStandings.Num() > 0 &&
		FinishedDrivers == UnsortedStandings.Num())
	{
		GS->SetRaceTiming(RaceStartWorldTimeSeconds, RaceElapsed);
		GS->SetRacePhase(EApexRacePhase::Finished);
		UE_LOG(LogApexVelocity, Log, TEXT("Race finished! Winner: %s (Effective Time: %.3fs)."),
			*UnsortedStandings[0].DriverName, UnsortedStandings[0].EffectiveRaceTimeSeconds);
	}
}

AApexTrackManager* AApexGameModeBase::FindOrInitializeTrackManager() const
{
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AApexTrackManager> It(World); It; ++It)
		{
			AApexTrackManager* Manager = *It;
			Manager->InitializeCircuit();
			return Manager;
		}
	}
	return nullptr;
}

void AApexGameModeBase::SyncVehicleLaunchLocks(bool bLocked) const
{
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AApexFormulaVehicle> It(World); It; ++It)
		{
			if (UApexVehicleMovementComponent* Movement = It->GetApexMovement())
			{
				Movement->SetRaceStartLocked(bLocked);
			}
		}
	}
}
