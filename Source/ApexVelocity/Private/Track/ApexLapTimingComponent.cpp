#include "Track/ApexLapTimingComponent.h"
#include "ApexVelocity.h"
#include "Core/ApexPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

UApexLapTimingComponent::UApexLapTimingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UApexLapTimingComponent::ConfigureCheckpoints(int32 InTotalCheckpoints)
{
	TotalCheckpoints = FMath::Max(2, InTotalCheckpoints);
	ResetTiming();
}

void UApexLapTimingComponent::ResetTiming()
{
	CurrentLap = 0;
	NextExpectedCheckpoint = 0;
	bCurrentLapValid = true;
	LapStartTimeSeconds = 0.0;
	SectorStartTimeSeconds = 0.0;
	LastLapTimeSeconds = 0.0;
	BestLapTimeSeconds = 0.0;
	CurrentSectorTimes.Reset();
	CompletedLaps.Reset();
	SyncOwnerPlayerState();
}

void UApexLapTimingComponent::InvalidateCurrentLap()
{
	if (!bCurrentLapValid)
	{
		return;
	}
	bCurrentLapValid = false;
	SyncOwnerPlayerState();
}

bool UApexLapTimingComponent::NotifyCheckpointCrossed(int32 CheckpointIndex, bool bIsFinishLine)
{
	const UWorld* World = GetWorld();
	const double NowSeconds = World ? World->GetTimeSeconds() : 0.0;
	return NotifyCheckpointCrossedAtTime(CheckpointIndex, bIsFinishLine, NowSeconds);
}

bool UApexLapTimingComponent::NotifyCheckpointCrossedAtTime(int32 CheckpointIndex, bool bIsFinishLine, double WorldTimeSeconds)
{
	if (TotalCheckpoints < 2 || CheckpointIndex < 0 || CheckpointIndex >= TotalCheckpoints)
	{
		return false;
	}

	// First crossing of Finish Line from the starting grid initiates Lap 1
	if (CurrentLap == 0)
	{
		if (!bIsFinishLine && CheckpointIndex != 0)
		{
			return false;
		}

		CurrentLap = 1;
		NextExpectedCheckpoint = 1 % TotalCheckpoints;
		bCurrentLapValid = true;
		LapStartTimeSeconds = WorldTimeSeconds;
		SectorStartTimeSeconds = WorldTimeSeconds;
		CurrentSectorTimes.Reset();
		SyncOwnerPlayerState();
		OnCheckpointPassed.Broadcast(CheckpointIndex, 0.0);
		UE_LOG(LogApexVelocity, Log, TEXT("Lap 1 started at %.3fs."), WorldTimeSeconds);
		return true;
	}

	// Reject out-of-order crossings (prevents shortcutting or reverse crossing)
	if (CheckpointIndex != NextExpectedCheckpoint)
	{
		return false;
	}

	const double SectorDuration = FMath::Max(0.0, WorldTimeSeconds - SectorStartTimeSeconds);
	CurrentSectorTimes.Add(SectorDuration);
	SectorStartTimeSeconds = WorldTimeSeconds;
	OnCheckpointPassed.Broadcast(CheckpointIndex, SectorDuration);

	if (bIsFinishLine || CheckpointIndex == 0)
	{
		const double CompletedLapTime = FMath::Max(0.0, WorldTimeSeconds - LapStartTimeSeconds);
		FApexLapRecord Record;
		Record.LapNumber = CurrentLap;
		Record.LapTimeSeconds = CompletedLapTime;
		Record.SectorTimesSeconds = CurrentSectorTimes;
		Record.bValidLap = bCurrentLapValid;
		CompletedLaps.Add(Record);

		LastLapTimeSeconds = CompletedLapTime;
		const bool bNewBest = bCurrentLapValid && (BestLapTimeSeconds <= 0.0 || CompletedLapTime < BestLapTimeSeconds);
		if (bNewBest)
		{
			BestLapTimeSeconds = CompletedLapTime;
			OnBestLapUpdated.Broadcast(BestLapTimeSeconds);
		}

		OnLapCompleted.Broadcast(Record, bNewBest);
		UE_LOG(LogApexVelocity, Log, TEXT("Lap %d completed in %s (Best: %s)."),
			Record.LapNumber, *FormatLapTime(CompletedLapTime), *FormatLapTime(BestLapTimeSeconds));

		++CurrentLap;
		NextExpectedCheckpoint = 1 % TotalCheckpoints;
		bCurrentLapValid = true;
		LapStartTimeSeconds = WorldTimeSeconds;
		CurrentSectorTimes.Reset();
		SyncOwnerPlayerState();
		return true;
	}

	NextExpectedCheckpoint = (CheckpointIndex + 1) % TotalCheckpoints;
	SyncOwnerPlayerState();
	return true;
}

double UApexLapTimingComponent::GetCurrentLapElapsedTime() const
{
	if (CurrentLap <= 0)
	{
		return 0.0;
	}
	const UWorld* World = GetWorld();
	const double NowSeconds = World ? World->GetTimeSeconds() : LapStartTimeSeconds;
	return FMath::Max(0.0, NowSeconds - LapStartTimeSeconds);
}

FString UApexLapTimingComponent::FormatLapTime(double TimeSeconds)
{
	if (TimeSeconds <= 0.0)
	{
		return TEXT("--:--.---");
	}

	const int32 TotalMillis = FMath::RoundToInt(TimeSeconds * 1000.0);
	const int32 Minutes = TotalMillis / 60000;
	const int32 Seconds = (TotalMillis % 60000) / 1000;
	const int32 Millis = TotalMillis % 1000;
	return FString::Printf(TEXT("%02d:%02d.%03d"), Minutes, Seconds, Millis);
}

void UApexLapTimingComponent::SyncOwnerPlayerState()
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn)
	{
		return;
	}

	if (AApexPlayerState* ApexPS = OwnerPawn->GetPlayerState<AApexPlayerState>())
	{
		ApexPS->UpdateLapTimingSummary(CurrentLap, CompletedLaps.Num(), LastLapTimeSeconds, BestLapTimeSeconds, NextExpectedCheckpoint, bCurrentLapValid);
	}
}
