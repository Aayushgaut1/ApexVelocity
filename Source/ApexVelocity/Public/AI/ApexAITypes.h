#pragma once

#include "CoreMinimal.h"
#include "ApexAITypes.generated.h"

/**
 * Configurable AI skill tier governing target pace, corner grip margin,
 * braking points, overtaking boldness, and defensive racecraft.
 */
UENUM(BlueprintType)
enum class EApexAIDifficulty : uint8
{
	Rookie   UMETA(DisplayName = "Rookie"),
	Amateur  UMETA(DisplayName = "Amateur"),
	Pro      UMETA(DisplayName = "Pro"),
	Champion UMETA(DisplayName = "Champion"),
	Legend   UMETA(DisplayName = "Legend")
};

/**
 * Tactical driving state computed each frame by AApexAIController.
 */
UENUM(BlueprintType)
enum class EApexAIBehaviorState : uint8
{
	RacingLine UMETA(DisplayName = "Optimal Racing Line"),
	Overtaking UMETA(DisplayName = "Overtaking"),
	Defending  UMETA(DisplayName = "Defending Inside Line"),
	Recovering UMETA(DisplayName = "Track Recovery")
};

/**
 * Tunable performance & racecraft parameters for an AI driver tier.
 */
USTRUCT(BlueprintType)
struct APEXVELOCITY_API FApexAIDifficultyConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|AI", meta = (ClampMin = "0.4", ClampMax = "1.1"))
	float TargetSpeedScale = 0.90f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|AI", meta = (ClampMin = "0.5", ClampMax = "1.1"))
	float CornerGripScale = 0.90f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|AI", meta = (ClampMin = "0.0"))
	float EarlyBrakingMarginMeters = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|AI", meta = (ClampMin = "0.4", ClampMax = "1.0"))
	float MaxThrottleScale = 0.94f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|AI", meta = (ClampMin = "2.0"))
	float SteerResponsiveness = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|AI", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float OvertakeAggression = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|AI", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DefenseAwareness = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|AI")
	bool bEnableABS = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|AI")
	bool bEnableTractionControl = true;

	static FApexAIDifficultyConfig ForDifficulty(EApexAIDifficulty Difficulty)
	{
		FApexAIDifficultyConfig Config;
		switch (Difficulty)
		{
		case EApexAIDifficulty::Rookie:
			Config.TargetSpeedScale = 0.72f;
			Config.CornerGripScale = 0.74f;
			Config.EarlyBrakingMarginMeters = 14.0f;
			Config.MaxThrottleScale = 0.80f;
			Config.SteerResponsiveness = 6.5f;
			Config.OvertakeAggression = 0.25f;
			Config.DefenseAwareness = 0.20f;
			Config.bEnableABS = true;
			Config.bEnableTractionControl = true;
			break;

		case EApexAIDifficulty::Amateur:
			Config.TargetSpeedScale = 0.82f;
			Config.CornerGripScale = 0.83f;
			Config.EarlyBrakingMarginMeters = 8.0f;
			Config.MaxThrottleScale = 0.88f;
			Config.SteerResponsiveness = 8.5f;
			Config.OvertakeAggression = 0.45f;
			Config.DefenseAwareness = 0.35f;
			Config.bEnableABS = true;
			Config.bEnableTractionControl = true;
			break;

		case EApexAIDifficulty::Pro:
		default:
			Config.TargetSpeedScale = 0.90f;
			Config.CornerGripScale = 0.91f;
			Config.EarlyBrakingMarginMeters = 4.0f;
			Config.MaxThrottleScale = 0.95f;
			Config.SteerResponsiveness = 10.5f;
			Config.OvertakeAggression = 0.65f;
			Config.DefenseAwareness = 0.55f;
			Config.bEnableABS = true;
			Config.bEnableTractionControl = true;
			break;

		case EApexAIDifficulty::Champion:
			Config.TargetSpeedScale = 0.96f;
			Config.CornerGripScale = 0.96f;
			Config.EarlyBrakingMarginMeters = 1.5f;
			Config.MaxThrottleScale = 0.98f;
			Config.SteerResponsiveness = 12.0f;
			Config.OvertakeAggression = 0.82f;
			Config.DefenseAwareness = 0.78f;
			Config.bEnableABS = true;
			Config.bEnableTractionControl = true;
			break;

		case EApexAIDifficulty::Legend:
			Config.TargetSpeedScale = 1.00f;
			Config.CornerGripScale = 1.00f;
			Config.EarlyBrakingMarginMeters = 0.0f;
			Config.MaxThrottleScale = 1.00f;
			Config.SteerResponsiveness = 13.5f;
			Config.OvertakeAggression = 0.95f;
			Config.DefenseAwareness = 0.90f;
			Config.bEnableABS = true;
			Config.bEnableTractionControl = true;
			break;
		}
		return Config;
	}
};

/**
 * Single sampled node along the solved optimal Formula racing line.
 */
USTRUCT(BlueprintType)
struct APEXVELOCITY_API FApexRacingLineNode
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Apex|AI")
	float DistanceCm = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|AI")
	FVector CenterLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|AI")
	FVector OptimalLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|AI")
	FVector TrackForward = FVector::ForwardVector;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|AI")
	FVector TrackRight = FVector::RightVector;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|AI")
	float OptimalLateralOffsetCm = 0.0f;

	/** Signed centerline curvature in radians per meter (+right turn, -left turn). */
	UPROPERTY(BlueprintReadOnly, Category = "Apex|AI")
	float CurvaturePerMeter = 0.0f;

	/** Physics-solved target speed along the racing line after braking & accel passes (km/h). */
	UPROPERTY(BlueprintReadOnly, Category = "Apex|AI")
	float TargetSpeedKMH = 120.0f;
};

/**
 * Control output snapshot generated by AApexAIController for diagnostics and unit tests.
 */
USTRUCT(BlueprintType)
struct APEXVELOCITY_API FApexAIDrivingCommand
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Apex|AI")
	float Throttle = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|AI")
	float Brake = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|AI")
	float Steer = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|AI")
	bool bEnableDRS = false;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|AI")
	float TargetSpeedKMH = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|AI")
	float TargetLateralOffsetCm = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|AI")
	EApexAIBehaviorState BehaviorState = EApexAIBehaviorState::RacingLine;
};
