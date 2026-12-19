#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "ApexPlayerState.generated.h"

/**
 * Replicated per-driver state for Apex Velocity.
 * Will store lap times, sector splits, race position, and penalties in Phase 5/8.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API AApexPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AApexPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Updates replicated lap and timing summary from UApexLapTimingComponent. */
	void UpdateLapTimingSummary(int32 InCurrentLap, double InLastLapTime, double InBestLapTime, int32 InNextCheckpoint);

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	int32 GetCurrentLap() const { return CurrentLap; }

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	double GetLastLapTimeSeconds() const { return LastLapTimeSeconds; }

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	double GetBestLapTimeSeconds() const { return BestLapTimeSeconds; }

	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	int32 GetNextCheckpointIndex() const { return NextCheckpointIndex; }

protected:
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Timing")
	int32 CurrentLap = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Timing")
	double LastLapTimeSeconds = 0.0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Timing")
	double BestLapTimeSeconds = 0.0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Timing")
	int32 NextCheckpointIndex = 0;
};
