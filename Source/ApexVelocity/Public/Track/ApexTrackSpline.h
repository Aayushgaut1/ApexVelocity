#pragma once

#include "CoreMinimal.h"
#include "Expansion/ApexExpansionTypes.h"
#include "GameFramework/Actor.h"
#include "ApexTrackSpline.generated.h"

class UMaterialInterface;
class UProceduralMeshComponent;
class USplineComponent;

/**
 * Closed-loop Formula racing circuit spline and procedural track surface generator.
 * Generates drivable asphalt, runoff aprons, raised curbs, and perimeter barriers,
 * and provides spline queries for starting grid placement and track limits.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API AApexTrackSpline : public AActor
{
	GENERATED_BODY()

public:
	AApexTrackSpline();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Rebuilds all procedural track, curb, runoff, and barrier mesh sections from TrackSpline. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Apex|Track")
	void BuildTrackGeometry();

	/** Loads one of the six international-inspired circuit layouts and rebuilds track geometry. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Track")
	void LoadCircuitLayout(EApexCircuitId CircuitId);

	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	EApexCircuitId GetActiveCircuitId() const { return ActiveCircuitId; }

	/** Returns the world transform for a 2x2 staggered Formula starting grid slot behind the start line. */
	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	FTransform GetStartingGridTransform(int32 GridSlotIndex) const;

	/** Returns total closed-loop centerline length in centimeters. */
	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	float GetTrackLengthCm() const;

	/** Returns the spline distance (cm) closest to WorldLocation. */
	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	float GetDistanceAlongTrack(const FVector& WorldLocation) const;

	/** Returns signed lateral offset (cm) from track centerline (+right, -left). */
	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	float GetSignedLateralOffset(const FVector& WorldLocation) const;

	/** Returns true if WorldLocation lies within the legal racing surface + curb tolerance. */
	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	bool IsWithinTrackLimits(const FVector& WorldLocation, float ExtraToleranceCm = 0.0f) const;

	/** Returns the lateral half-width from centerline to the inner barrier wall (cm). */
	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	float GetBarrierHalfWidthCm() const { return (TrackWidthCm * 0.5f) + CurbWidthCm + RunoffWidthCm; }

	/** Queries closest spline location and signed lateral offset in a single spline pass. */
	void GetClosestTrackPointInfo(const FVector& WorldLocation, FVector& OutClosestLocation, float& OutSignedLateralOffset) const;

	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	USplineComponent* GetTrackSpline() const { return TrackSpline; }

	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	float GetTrackWidthCm() const { return TrackWidthCm; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Track")
	TObjectPtr<USplineComponent> TrackSpline;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Track")
	TObjectPtr<UProceduralMeshComponent> TrackMesh;

	/** Width of the main asphalt racing surface (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|Track|Dimensions", meta = (ClampMin = "600.0"))
	float TrackWidthCm = 1400.0f;

	/** Width of raised rumble curbs along both track edges (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|Track|Dimensions", meta = (ClampMin = "0.0"))
	float CurbWidthCm = 120.0f;

	/** Width of runoff apron outside each curb before the perimeter barrier (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|Track|Dimensions", meta = (ClampMin = "0.0"))
	float RunoffWidthCm = 420.0f;

	/** Height of left/right perimeter safety barriers (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|Track|Dimensions", meta = (ClampMin = "60.0"))
	float BarrierHeightCm = 220.0f;

	/** Thickness of solid left/right perimeter safety barrier walls (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|Track|Dimensions", meta = (ClampMin = "20.0"))
	float BarrierThicknessCm = 80.0f;

	/** Distance between procedural cross-section samples along the spline (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|Track|Dimensions", meta = (ClampMin = "100.0"))
	float SampleStepCm = 250.0f;

	/** Longitudinal spacing between staggered Formula grid rows (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|Track|Grid", meta = (ClampMin = "400.0"))
	float GridRowSpacingCm = 1050.0f;

	/** Lateral offset from centerline for left/right grid columns (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|Track|Grid", meta = (ClampMin = "100.0"))
	float GridColumnOffsetCm = 265.0f;

	/** Distance behind the start/finish line where P1 pole position sits (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|Track|Grid", meta = (ClampMin = "400.0"))
	float PoleDistanceBehindStartCm = 850.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apex|Track|Materials")
	TObjectPtr<UMaterialInterface> AsphaltMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apex|Track|Materials")
	TObjectPtr<UMaterialInterface> CurbMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apex|Track|Materials")
	TObjectPtr<UMaterialInterface> RunoffMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apex|Track|Materials")
	TObjectPtr<UMaterialInterface> BarrierMaterial;

private:
	void InitializeDefaultCircuitSpline();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apex|Track", meta = (AllowPrivateAccess = "true"))
	EApexCircuitId ActiveCircuitId = EApexCircuitId::Silverhurst;
};
