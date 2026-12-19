#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "AI/ApexAITypes.h"
#include "ApexRacingLineSolver.generated.h"

class AApexTrackSpline;

/**
 * Computes and caches an apex-optimizing Formula racing line and physics-based
 * cornering/braking speed profile for any closed-loop AApexTrackSpline.
 */
UCLASS(BlueprintType)
class APEXVELOCITY_API UApexRacingLineSolver : public UObject
{
	GENERATED_BODY()

public:
	/** Samples TrackSpline and solves lateral apex offsets + cornering/braking speed limits. */
	UFUNCTION(BlueprintCallable, Category = "Apex|AI")
	bool BuildFromTrackSpline(const AApexTrackSpline* TrackSpline, float SampleStepCm = 500.0f);

	/** Queries the interpolated racing line node at a spline distance (cm, automatically wrapped). */
	UFUNCTION(BlueprintPure, Category = "Apex|AI")
	FApexRacingLineNode SampleAtDistance(float DistanceCm, float ExtraLateralOffsetCm = 0.0f) const;

	/** Returns minimum target speed within [DistanceCm, DistanceCm + WindowLengthCm] for braking anticipation. */
	UFUNCTION(BlueprintPure, Category = "Apex|AI")
	float GetMinimumUpcomingSpeedKMH(float DistanceCm, float WindowLengthCm) const;

	UFUNCTION(BlueprintPure, Category = "Apex|AI")
	bool IsBuilt() const { return Nodes.Num() >= 8; }

	UFUNCTION(BlueprintPure, Category = "Apex|AI")
	int32 GetNodeCount() const { return Nodes.Num(); }

	UFUNCTION(BlueprintPure, Category = "Apex|AI")
	float GetTrackLengthCm() const { return TrackLengthCm; }

	UFUNCTION(BlueprintPure, Category = "Apex|AI")
	float GetMaxUsableHalfWidthCm() const { return MaxUsableHalfWidthCm; }

	UFUNCTION(BlueprintPure, Category = "Apex|AI")
	const TArray<FApexRacingLineNode>& GetNodes() const { return Nodes; }

private:
	float WrapDistance(float DistanceCm) const;

	UPROPERTY()
	TArray<FApexRacingLineNode> Nodes;

	float TrackLengthCm = 0.0f;
	float StepCm = 500.0f;
	float MaxUsableHalfWidthCm = 520.0f;
};
