#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Racing/ApexRaceTypes.h"
#include "ApexTrackLimitsComponent.generated.h"

class AApexTrackSpline;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
	FOnApexTrackLimitStewardAction,
	EApexPenaltyType, ActionType,
	int32, TotalWarnings,
	float, AddedPenaltySeconds);

/**
 * Monitors vehicle compliance with circuit track limits against AApexTrackSpline.
 * Invalidates active laps on off-track excursions, tracks steward warnings, and applies
 * configurable time penalties after exceeding free warnings.
 */
UCLASS(ClassGroup = (Racing), meta = (BlueprintSpawnableComponent))
class APEXVELOCITY_API UApexTrackLimitsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UApexTrackLimitsComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Explicitly links the active circuit spline (auto-discovered if omitted). */
	UFUNCTION(BlueprintCallable, Category = "Apex|TrackLimits")
	void SetTrackSpline(AApexTrackSpline* InTrackSpline);

	/** Evaluates track limits at a specific world location and delta time (deterministic test/steward entry point). */
	UFUNCTION(BlueprintCallable, Category = "Apex|TrackLimits")
	void EvaluateLocationAtSpeed(const FVector& WorldLocation, float SpeedKMH, float DeltaTime, bool bRaceActive);

	/** Resets warning counters, off-track state, and penalty accumulators. */
	UFUNCTION(BlueprintCallable, Category = "Apex|TrackLimits")
	void ResetTrackLimitsState();

	UFUNCTION(BlueprintPure, Category = "Apex|TrackLimits")
	bool IsCurrentlyOffTrack() const { return bIsOffTrack; }

	UFUNCTION(BlueprintPure, Category = "Apex|TrackLimits")
	int32 GetWarningCount() const { return WarningCount; }

	UFUNCTION(BlueprintPure, Category = "Apex|TrackLimits")
	int32 GetMaxFreeWarnings() const { return MaxFreeWarnings; }

	UFUNCTION(BlueprintPure, Category = "Apex|TrackLimits")
	float GetAccumulatedPenaltySeconds() const { return AccumulatedPenaltySeconds; }

	UPROPERTY(BlueprintAssignable, Category = "Apex|TrackLimits")
	FOnApexTrackLimitStewardAction OnStewardAction;

protected:
	/** Extra lateral margin beyond curb width before triggering track limits (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|TrackLimits", meta = (ClampMin = "0.0"))
	float ExtraToleranceCm = 35.0f;

	/** Minimum vehicle speed (km/h) required to register a track limits breach. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|TrackLimits", meta = (ClampMin = "0.0"))
	float MinimumSpeedKMH = 20.0f;

	/** Continuous time inside track limits required to re-arm warning detection (seconds). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|TrackLimits", meta = (ClampMin = "0.05"))
	float ReentryRearmSeconds = 0.25f;

	/** Number of free warnings allowed before time penalties are issued. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|TrackLimits", meta = (ClampMin = "0"))
	int32 MaxFreeWarnings = 3;

	/** Frequency (in violations past MaxFreeWarnings) at which a time penalty is issued. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|TrackLimits", meta = (ClampMin = "1"))
	int32 WarningsPerPenaltyAfterMax = 1;

	/** Time penalty added per punishable track limits offense (seconds). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|TrackLimits", meta = (ClampMin = "1.0"))
	float PenaltySecondsPerOffense = 5.0f;

private:
	void AutoDiscoverTrackSpline();
	void RegisterExcursionViolation();

	UPROPERTY()
	TObjectPtr<AApexTrackSpline> TrackSpline;

	bool bIsOffTrack = false;
	bool bViolationRecordedForExcursion = false;
	float OnTrackRecoveryTimer = 0.0f;
	int32 WarningCount = 0;
	float AccumulatedPenaltySeconds = 0.0f;
};
