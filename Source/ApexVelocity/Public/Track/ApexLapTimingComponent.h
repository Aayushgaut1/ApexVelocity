#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ApexLapTimingComponent.generated.h"

/**
 * Immutable record of a single completed racing lap with sector splits.
 */
USTRUCT(BlueprintType)
struct APEXVELOCITY_API FApexLapRecord
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Timing")
	int32 LapNumber = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Timing")
	double LapTimeSeconds = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Timing")
	TArray<double> SectorTimesSeconds;

	UPROPERTY(BlueprintReadOnly, Category = "Timing")
	bool bValidLap = true;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnApexCheckpointPassed, int32, CheckpointIndex, double, SectorTimeSeconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnApexLapCompleted, const FApexLapRecord&, CompletedLap, bool, bNewBestLap);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnApexBestLapUpdated, double, NewBestLapTimeSeconds);

/**
 * Tracks ordered checkpoint progression, lap counts, sector splits, and best lap times
 * for any vehicle pawn (player or AI).
 */
UCLASS(ClassGroup = (Racing), meta = (BlueprintSpawnableComponent))
class APEXVELOCITY_API UApexLapTimingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UApexLapTimingComponent();

	/** Configures total ordered checkpoints (must be >= 2 for valid lap loops). */
	UFUNCTION(BlueprintCallable, Category = "Apex|Timing")
	void ConfigureCheckpoints(int32 InTotalCheckpoints);

	/** Resets all lap counts, checkpoint progression, and timing records. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Timing")
	void ResetTiming();

	/** Processes a checkpoint or finish-line crossing using the world clock. Returns true if progression advanced. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Timing")
	bool NotifyCheckpointCrossed(int32 CheckpointIndex, bool bIsFinishLine);

	/** Deterministic time-injected overload for automated testing and server replay. */
	bool NotifyCheckpointCrossedAtTime(int32 CheckpointIndex, bool bIsFinishLine, double WorldTimeSeconds);

	/** Marks the active lap as invalid (e.g., track limits violation). */
	UFUNCTION(BlueprintCallable, Category = "Apex|Timing")
	void InvalidateCurrentLap();

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	int32 GetCurrentLap() const { return CurrentLap; }

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	int32 GetCompletedLapsCount() const { return CompletedLaps.Num(); }

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	int32 GetTotalCheckpoints() const { return TotalCheckpoints; }

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	bool IsCurrentLapValid() const { return bCurrentLapValid; }

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	int32 GetNextExpectedCheckpoint() const { return NextExpectedCheckpoint; }

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	double GetLastLapTime() const { return LastLapTimeSeconds; }

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	double GetBestLapTime() const { return BestLapTimeSeconds; }

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	double GetCurrentLapElapsedTime() const;

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	const TArray<FApexLapRecord>& GetCompletedLaps() const { return CompletedLaps; }

	/** Formats seconds as MM:SS.mmm (or --:--.--- if <= 0). */
	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	static FString FormatLapTime(double TimeSeconds);

	UPROPERTY(BlueprintAssignable, Category = "Apex|Timing")
	FOnApexCheckpointPassed OnCheckpointPassed;

	UPROPERTY(BlueprintAssignable, Category = "Apex|Timing")
	FOnApexLapCompleted OnLapCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Apex|Timing")
	FOnApexBestLapUpdated OnBestLapUpdated;

private:
	void SyncOwnerPlayerState();

	int32 TotalCheckpoints = 4;
	int32 CurrentLap = 0;
	int32 NextExpectedCheckpoint = 0;
	bool bCurrentLapValid = true;

	double LapStartTimeSeconds = 0.0;
	double SectorStartTimeSeconds = 0.0;
	double LastLapTimeSeconds = 0.0;
	double BestLapTimeSeconds = 0.0;

	TArray<double> CurrentSectorTimes;
	TArray<FApexLapRecord> CompletedLaps;
};
