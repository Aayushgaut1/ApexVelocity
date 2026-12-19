#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Racing/ApexRaceTypes.h"
#include "ApexPlayerState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnApexDriverStewardAlert, const FApexPenaltyRecord&, LatestPenalty, int32, TotalWarnings);

/**
 * Replicated per-driver state for Apex Velocity.
 * Stores lap times, race position, track-limit warnings, time penalties, and finish classification.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API AApexPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AApexPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Updates replicated lap and timing summary from UApexLapTimingComponent. */
	void UpdateLapTimingSummary(
		int32 InCurrentLap,
		int32 InCompletedLaps,
		double InLastLapTime,
		double InBestLapTime,
		int32 InNextCheckpoint,
		bool bInCurrentLapValid);

	/** Updates authoritative 1-based race standing position. */
	void SetRacePosition(int32 InPosition);

	/** Records a track limits infraction (warning and optional time penalty). */
	void RecordTrackLimitInfraction(int32 NewWarningCount, float AddedPenaltySeconds, int32 LapNumber, const FString& Reason);

	/** Applies an explicit steward time penalty. */
	void ApplyTimePenalty(float Seconds, EApexPenaltyType PenaltyType, int32 LapNumber, const FString& Reason);

	/** Marks driver as having finished the configured race distance. */
	void MarkRaceFinished(double RawFinishTimeSeconds);

	/** Resets race-specific timing, position, and penalty counters. */
	void ResetRaceStats();

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	int32 GetCurrentLap() const { return CurrentLap; }

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	int32 GetCompletedLaps() const { return CompletedLaps; }

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	double GetLastLapTimeSeconds() const { return LastLapTimeSeconds; }

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	double GetBestLapTimeSeconds() const { return BestLapTimeSeconds; }

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	int32 GetNextCheckpointIndex() const { return NextCheckpointIndex; }

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	bool IsCurrentLapValid() const { return bCurrentLapValid; }

	UFUNCTION(BlueprintPure, Category = "Apex|Racing")
	int32 GetRacePosition() const { return RacePosition; }

	UFUNCTION(BlueprintPure, Category = "Apex|Steward")
	int32 GetTrackLimitWarnings() const { return TrackLimitWarnings; }

	UFUNCTION(BlueprintPure, Category = "Apex|Steward")
	float GetTotalPenaltySeconds() const { return TotalPenaltySeconds; }

	UFUNCTION(BlueprintPure, Category = "Apex|Racing")
	bool HasFinishedRace() const { return bHasFinishedRace; }

	UFUNCTION(BlueprintPure, Category = "Apex|Racing")
	double GetFinishRaceTimeSeconds() const { return FinishRaceTimeSeconds; }

	UFUNCTION(BlueprintPure, Category = "Apex|Racing")
	double GetEffectiveFinishTimeSeconds() const { return EffectiveFinishTimeSeconds; }

	UFUNCTION(BlueprintPure, Category = "Apex|Steward")
	const TArray<FApexPenaltyRecord>& GetPenaltyHistory() const { return PenaltyHistory; }

	UPROPERTY(BlueprintAssignable, Category = "Apex|Steward")
	FOnApexDriverStewardAlert OnStewardAlert;

protected:
	UFUNCTION()
	void OnRep_StewardState();

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Timing")
	int32 CurrentLap = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Timing")
	int32 CompletedLaps = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Timing")
	double LastLapTimeSeconds = 0.0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Timing")
	double BestLapTimeSeconds = 0.0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Timing")
	int32 NextCheckpointIndex = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Timing")
	bool bCurrentLapValid = true;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Racing")
	int32 RacePosition = 1;

	UPROPERTY(ReplicatedUsing = OnRep_StewardState, BlueprintReadOnly, Category = "Apex|Steward")
	int32 TrackLimitWarnings = 0;

	UPROPERTY(ReplicatedUsing = OnRep_StewardState, BlueprintReadOnly, Category = "Apex|Steward")
	float TotalPenaltySeconds = 0.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Racing")
	bool bHasFinishedRace = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Racing")
	double FinishRaceTimeSeconds = 0.0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Racing")
	double EffectiveFinishTimeSeconds = 0.0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Steward")
	TArray<FApexPenaltyRecord> PenaltyHistory;
};
