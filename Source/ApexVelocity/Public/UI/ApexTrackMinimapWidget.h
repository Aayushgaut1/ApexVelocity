#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ApexTrackMinimapWidget.generated.h"

class AApexTrackSpline;

/** Live marker entry drawn on the circuit minimap for a player or AI vehicle. */
struct FApexMinimapMarker
{
	FVector WorldLocation = FVector::ZeroVector;
	FVector2D ForwardDir2D = FVector2D(1.0f, 0.0f);
	FLinearColor Color = FLinearColor::White;
	bool bIsPlayer = false;
	bool bIsFocusedAI = false;
};

/**
 * Pure Slate/UMG broadcast circuit minimap rendering the closed-loop track spline,
 * start/finish line bar, color-coded AI opponent markers, and a heading-aware player dot.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API UApexTrackMinimapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UApexTrackMinimapWidget(const FObjectInitializer& ObjectInitializer);

	/** Updates cached spline points (once per circuit) and live vehicle marker positions. */
	UFUNCTION(BlueprintCallable, Category = "Apex|UI")
	void RefreshMapData();

	/** Projects a world X/Y coordinate onto minimap canvas space while preserving circuit aspect ratio. */
	UFUNCTION(BlueprintPure, Category = "Apex|UI")
	FVector2D ProjectWorldToMap(const FVector& WorldLocation, const FVector2D& CanvasSize) const;

	UFUNCTION(BlueprintPure, Category = "Apex|UI")
	int32 GetCachedTrackPointCount() const { return CachedTrackPoints.Num(); }

	UFUNCTION(BlueprintPure, Category = "Apex|UI")
	int32 GetTrackedVehicleMarkerCount() const { return LiveMarkers.Num(); }

	UFUNCTION(BlueprintPure, Category = "Apex|UI")
	bool HasPlayerMarker() const { return bHasPlayerMarker; }

protected:
	virtual int32 NativePaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|Minimap", meta = (ClampMin = "8.0"))
	float PaddingPx = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|Minimap", meta = (ClampMin = "24"))
	int32 SplineSampleCount = 140;

private:
	void CacheTrackSplineIfNeeded(UWorld* World);

	TWeakObjectPtr<AApexTrackSpline> CachedTrackActor;
	TArray<FVector> CachedTrackPoints;
	FVector StartFinishWorldPos = FVector::ZeroVector;
	FVector2D StartFinishNormal2D = FVector2D(0.0f, 1.0f);
	FVector2D BoundsMin = FVector2D::ZeroVector;
	FVector2D BoundsMax = FVector2D(1000.0f, 1000.0f);

	TArray<FApexMinimapMarker> LiveMarkers;
	bool bHasPlayerMarker = false;
};
