#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ApexCheckpoint.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UPrimitiveComponent;

/**
 * Ordered track sector checkpoint and start/finish line trigger volume.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API AApexCheckpoint : public AActor
{
	GENERATED_BODY()

public:
	AApexCheckpoint();

	/** Configures checkpoint index, finish-line flag, track distance, and gate visuals. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Track")
	void ConfigureCheckpoint(int32 InCheckpointIndex, bool bInIsFinishLine, float InTrackDistanceCm, float InGateWidthCm = 1520.0f);

	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	int32 GetCheckpointIndex() const { return CheckpointIndex; }

	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	bool IsFinishLine() const { return bIsFinishLine; }

	UFUNCTION(BlueprintPure, Category = "Apex|Track")
	float GetTrackDistanceCm() const { return TrackDistanceCm; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Track")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Track|Visuals")
	TObjectPtr<UStaticMeshComponent> LeftPylonMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Track|Visuals")
	TObjectPtr<UStaticMeshComponent> RightPylonMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Track|Visuals")
	TObjectPtr<UStaticMeshComponent> OverheadBannerMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apex|Track")
	int32 CheckpointIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apex|Track")
	bool bIsFinishLine = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apex|Track")
	float TrackDistanceCm = 0.0f;

private:
	UFUNCTION()
	void HandleTriggerBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	void UpdateVisualGantry(float GateWidthCm);
};
