#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ApexTrackManager.generated.h"

class AApexCheckpoint;
class AApexTrackSpline;
class UApexRacingLineSolver;

/**
 * Coordinates the active circuit spline, ordered sector checkpoints, finish line,
 * and starting grid spawn slots for a racing level.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API AApexTrackManager : public AActor
{
	GENERATED_BODY()

public:
	AApexTrackManager();

	/** Ensures TrackSpline is linked and ordered checkpoints exist along the circuit. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Track")
	void InitializeCircuit();

	/** Returns the world transform for a starting grid slot (0 = P1 Pole). */
	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	FTransform GetGridSpawnTransform(int32 GridSlotIndex) const;

	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	AApexTrackSpline* GetTrackSpline() const { return TrackSpline; }

	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	int32 GetTotalCheckpoints() const { return Checkpoints.Num(); }

	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	const TArray<AApexCheckpoint*>& GetCheckpoints() const { return Checkpoints; }

	UFUNCTION(BlueprintPure, Category = "Apex|AI")
	UApexRacingLineSolver* GetRacingLineSolver() const { return RacingLineSolver; }

protected:
	virtual void BeginPlay() override;

	/** Reference to the circuit spline actor in the level (auto-discovered if unset). */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Apex|Track")
	TObjectPtr<AApexTrackSpline> TrackSpline;

	/** Ordered checkpoints (0 = Finish Line). Auto-generated if empty and bAutoGenerateCheckpoints is true. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Apex|Track")
	TArray<TObjectPtr<AApexCheckpoint>> Checkpoints;

	/** Automatically spawns evenly spaced checkpoints along TrackSpline if Checkpoints is empty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|Track")
	bool bAutoGenerateCheckpoints = true;

	/** Number of checkpoints (including Finish Line at index 0) when auto-generating. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|Track", meta = (ClampMin = "2", ClampMax = "32"))
	int32 AutoCheckpointCount = 4;

private:
	void AutoDiscoverTrackSpline();
	void SpawnOrderedCheckpoints();
	void ConfigureVehicleTimingComponents();

	bool bIsInitialized = false;

	UPROPERTY(Transient)
	TObjectPtr<UApexRacingLineSolver> RacingLineSolver;
};
