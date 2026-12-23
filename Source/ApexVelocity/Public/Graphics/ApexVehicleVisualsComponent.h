#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ApexVehicleVisualsComponent.generated.h"

class UMaterialInstanceDynamic;
class UNiagaraComponent;
class UNiagaraSystem;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;
class AApexWeatherManager;

/**
 * Attaches sculpted Nanite Formula bodywork, animated wheels (spin/steer/suspension),
 * cockpit Formula steering wheel + RPM LEDs, driver helmet, animated DRS rear wing flap,
 * steerable thermal carbon brake discs, rear rain/brake light, team liveries, and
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
	void UpdateVisualsFromState(
		float SpeedKMH,
		float BrakeInput,
		bool bDRSOpen,
		bool bWheelSlipping,
		float Wetness,
		float DeltaTime,
		float SteerInput = 0.0f,
		float NormalizedRPM = 0.0f);

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	int32 GetTeamLiveryIndex() const { return CurrentTeamIndex; }

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	float GetBrakeHeatLevel() const { return BrakeHeatLevel; }

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	float GetDRSFlapAngleDeg() const { return CurrentDRSFlapAngleDeg; }

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	float GetWheelSteerAngleDeg(int32 WheelIndex) const;

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	float GetWheelSpinAngleDeg(int32 WheelIndex) const;

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	float GetWheelSuspensionOffsetCm(int32 WheelIndex) const;

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	float GetSteeringWheelRollDeg() const { return CurrentSteeringWheelRollDeg; }

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	float GetChassisBodyRollDeg() const { return CurrentChassisRollDeg; }

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	float GetChassisBodyPitchDeg() const { return CurrentChassisPitchDeg; }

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

	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	UStaticMeshComponent* GetSteeringWheelMesh() const { return SteeringWheelMesh; }

private:
	void BuildVisualAttachments();
	void ApplyWheelAndSteeringAnimations(float SpeedKMH, float SteerInput, float NormalizedRPM, float LateralG, float LongitudinalG, float DeltaTime);

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> ChassisVisualPivot;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ChassisBodyMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> DriverHelmetMesh;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> SteeringWheelPivot;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> SteeringWheelMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> RearWingFlapMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> RearRainLightMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ExhaustFlameMesh;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> TeamLogoPlates;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TeamLogoMID;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> WheelHubPivots;

	UPROPERTY(Transient)
	TArray<FVector> WheelHubBaseOffsets;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> BrakeDiscMeshes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> WheelVisualMeshes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> SuspensionArmMeshes;

	UPROPERTY(Transient)
	TArray<FVector> SuspensionInboardMounts;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LiveryMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> AccentMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> WheelAccentMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HelmetLiveryMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> SteeringLEDMID;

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

	TWeakObjectPtr<AApexWeatherManager> CachedWeatherManager;
	bool bWeatherManagerSearched = false;

	int32 CurrentTeamIndex = 0;
	float BrakeHeatLevel = 0.0f;
	float CurrentDRSFlapAngleDeg = 0.0f;
	float CurrentSteeringWheelRollDeg = 0.0f;
	float CurrentChassisRollDeg = 0.0f;
	float CurrentChassisPitchDeg = 0.0f;
	float CurrentChassisHeaveCm = 0.0f;
	float RainLightBlinkTimer = 0.0f;
	float SyntheticWheelSpinDeg = 0.0f;
	int32 CachedTireCompoundIdx = -1;
	int32 LastObservedGear = 1;
	float ExhaustFlameTimer = 0.0f;
	float CurrentHelmetYawDeg = 0.0f;
	float CachedWheelSteerDeg[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	float CachedWheelSpinDeg[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	float CachedWheelSuspCm[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	bool bTireSmokeActive = false;
	bool bSparksActive = false;
	bool bRainSprayActive = false;
	bool bAttachmentsBuilt = false;
};
