#pragma once

#include "CoreMinimal.h"
#include "ApexRaceTypes.generated.h"

class AApexPlayerState;

/**
 * Authoritative session phase for an Apex Velocity race.
 */
UENUM(BlueprintType)
enum class EApexRacePhase : uint8
{
	WaitingToStart UMETA(DisplayName = "Waiting To Start"),
	Countdown      UMETA(DisplayName = "Start Lights Countdown"),
	Racing         UMETA(DisplayName = "Racing"),
	Finished       UMETA(DisplayName = "Finished")
};

/**
 * Steward infraction/penalty classification.
 */
UENUM(BlueprintType)
enum class EApexPenaltyType : uint8
{
	None             UMETA(DisplayName = "None"),
	Warning          UMETA(DisplayName = "Track Limits Warning"),
	LapInvalidation  UMETA(DisplayName = "Lap Invalidated"),
	TimePenalty      UMETA(DisplayName = "Time Penalty")
};

/**
 * Immutable steward penalty/warning record stored on AApexPlayerState.
 */
USTRUCT(BlueprintType)
struct APEXVELOCITY_API FApexPenaltyRecord
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Steward")
	EApexPenaltyType PenaltyType = EApexPenaltyType::None;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Steward")
	float TimePenaltySeconds = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Steward")
	int32 LapNumber = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Steward")
	FString Reason;
};

/**
 * Live or final race classification entry replicated via AApexGameStateBase.
 */
USTRUCT(BlueprintType)
struct APEXVELOCITY_API FApexDriverStanding
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	int32 Position = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	FString DriverName;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	int32 PlayerId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	TObjectPtr<AApexPlayerState> PlayerState = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	int32 CurrentLap = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	int32 CompletedLaps = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	int32 NextCheckpointIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	double TrackProgressScore = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	double BestLapTimeSeconds = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	double LastLapTimeSeconds = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	double TotalRaceTimeSeconds = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	float PenaltySeconds = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	double EffectiveRaceTimeSeconds = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	double GapToLeaderSeconds = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	double IntervalAheadSeconds = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Racing")
	bool bFinished = false;
};
