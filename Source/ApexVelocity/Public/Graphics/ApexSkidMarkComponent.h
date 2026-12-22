#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ProceduralMeshComponent.h"
#include "ApexSkidMarkComponent.generated.h"

class UMaterialInterface;

/**
 * Generates persistent world-space rubber tire skid ribbons along sliding or locking Formula tires
 * using a fixed-budget procedural mesh ring buffer for zero-GC performance.
 */
UCLASS(ClassGroup = (Graphics), meta = (BlueprintSpawnableComponent))
class APEXVELOCITY_API UApexSkidMarkComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UApexSkidMarkComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Appends a tire skid segment for WheelIndex [0..3] when SlipIntensity exceeds threshold. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Graphics")
	void RecordWheelContactSkid(int32 WheelIndex, const FVector& ContactWorldPos, const FVector& ForwardDir, float SlipIntensity);

	/** Breaks continuous ribbon links for WheelIndex when tire regains full traction or lifts. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Graphics")
	void EndSkidTrailForWheel(int32 WheelIndex);

	/** Clears all generated skid geometry. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Graphics")
	void ClearAllSkidMarks();

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	int32 GetActiveSkidQuadCount() const { return ActiveQuadCount; }

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Graphics", meta = (ClampMin = "16", ClampMax = "1024"))
	int32 MaxSkidQuads = 240;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Graphics", meta = (ClampMin = "10.0"))
	float FrontTireHalfWidthCm = 14.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Graphics", meta = (ClampMin = "10.0"))
	float RearTireHalfWidthCm = 19.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Graphics", meta = (ClampMin = "5.0"))
	float MinSegmentLengthCm = 45.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Graphics")
	TObjectPtr<UMaterialInterface> SkidMarkMaterial;

private:
	struct FWheelTrailState
	{
		bool bHasPreviousPoint = false;
		FVector PrevLeft = FVector::ZeroVector;
		FVector PrevRight = FVector::ZeroVector;
		FVector PrevCenter = FVector::ZeroVector;
	};

	void EnsureSkidMeshCreated();
	void RebuildMeshSection();

	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> SkidMesh;

	FWheelTrailState WheelTrails[4];
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FColor> Colors;
	TArray<FProcMeshTangent> Tangents;

	int32 CachedWheelBoneIndices[4] = { INDEX_NONE, INDEX_NONE, INDEX_NONE, INDEX_NONE };
	bool bBoneIndicesCached = false;
	bool bMeshSectionCreated = false;
	float RebuildCooldownSeconds = 0.0f;
	int32 WriteCursorQuad = 0;
	int32 ActiveQuadCount = 0;
	bool bMeshDirty = false;
};
