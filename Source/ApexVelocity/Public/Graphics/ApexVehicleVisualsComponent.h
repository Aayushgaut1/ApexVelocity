#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ApexVehicleVisualsComponent.generated.h"

class UMaterialInstanceDynamic;
class UNiagaraComponent;
class UNiagaraSystem;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 * Attaches sculpted Nanite Formula bodywork, animated DRS rear wing flap,
 * thermal carbon brake discs, rear rain/brake light, team liveries, and
 * Niagara tire smoke / floor sparks / rain spray emitters to AApexFormulaVehicle.
 */
UCLASS(ClassGroup = (Graphics), meta = (BlueprintSpawnableComponent))
class APEXVELOCITY_API UApexVehicleVisualsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UApexVehicleVisualsComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Applies one of the curated Formula team metallic liveries onto ChassisBodyMesh slot 0. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Graphics")
	void ApplyTeamLivery(int32 TeamIndex);

	/** Evaluates visual animations, glow shaders, and Niagara VFX for a specific telemetry state. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Graphics")
	void UpdateVisualsFromState(float SpeedKMH, float BrakeInput, bool bDRSOpen, bool bWheelSlipping, float Wetness, float DeltaTime);

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	int32 GetTeamLiveryIndex() const { return CurrentTeamIndex; }

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	float GetBrakeHeatLevel() const { return BrakeHeatLevel; }

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	float GetDRSFlapAngleDeg() const { return CurrentDRSFlapAngleDeg; }

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	bool AreTireSmokeActive() const { return bTireSmokeActive; }

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	bool AreSparksActive() const { return bSparksActive; }

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	bool IsRainSprayActive() const { return bRainSprayActive; }

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	UStaticMeshComponent* GetChassisBodyMesh() const { return ChassisBodyMesh; }

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	UStaticMeshComponent* GetRearWingFlapMesh() const { return RearWingFlapMesh; }

private:
	void BuildVisualAttachments();

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ChassisBodyMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> RearWingFlapMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> RearRainLightMesh;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> BrakeDiscMeshes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> WheelVisualMeshes;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LiveryMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BrakeHeatMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RainLightMID;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> TireSmokeLeftNiagara;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> TireSmokeRightNiagara;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> FloorSparksNiagara;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> RainSprayNiagara;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> SparksPointLight;

	int32 CurrentTeamIndex = 0;
	float BrakeHeatLevel = 0.0f;
	float CurrentDRSFlapAngleDeg = 0.0f;
	float RainLightBlinkTimer = 0.0f;
	bool bTireSmokeActive = false;
	bool bSparksActive = false;
	bool bRainSprayActive = false;
	bool bAttachmentsBuilt = false;
};
