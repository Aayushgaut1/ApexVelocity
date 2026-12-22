#pragma once

#include "CoreMinimal.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Expansion/ApexExpansionTypes.h"
#include "ApexVehicleMovementComponent.generated.h"

/**
 * Snapshot of live Formula vehicle telemetry for HUD, AI, and replay/logging systems.
 */
USTRUCT(BlueprintType)
struct APEXVELOCITY_API FApexVehicleTelemetry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float SpeedKMH = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float SpeedMPH = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float EngineRPM = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float MaxRPM = 15000.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float NormalizedRPM = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	int32 CurrentGear = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float Throttle = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float Brake = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float Steering = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float LateralG = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float LongitudinalG = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	bool bDRSActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	bool bABSActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	bool bWheelSlipping = false;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float FrontSteerAngleDeg = 0.0f;
};

/**
 * Per-wheel live animation snapshot exported from Chaos wheel state for mesh transforms.
 */
USTRUCT(BlueprintType)
struct APEXVELOCITY_API FApexWheelVisualState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float SteerAngleDeg = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float RotationAngleDeg = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float AngularVelocity = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float SuspensionOffsetCm = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	bool bInContact = false;
};

/**
 * Custom Chaos wheeled vehicle movement component tuned for Formula-style racing physics.
 * Adds configurable DRS aero state, brake bias balancing, driver aid toggles, and live telemetry.
 */
UCLASS(ClassGroup = (Physics), meta = (BlueprintSpawnableComponent))
class APEXVELOCITY_API UApexVehicleMovementComponent : public UChaosWheeledVehicleMovementComponent
{
	GENERATED_BODY()

public:
	UApexVehicleMovementComponent(const FObjectInitializer& ObjectInitializer);

	virtual void PreTickGT(float DeltaTime) override;
	virtual bool CanCreateVehicle() const override;

	/** Enables or disables Drag Reduction System (DRS). Automatically closes if braking or below speed threshold. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Aero")
	void SetDRSEnabled(bool bEnable);

	UFUNCTION(BlueprintCallable, Category = "Apex|Aero")
	void ToggleDRS();

	UFUNCTION(BlueprintPure, Category = "Apex|Aero")
	bool IsDRSEnabled() const { return bDRSEnabled; }

	/** Adjusts front/rear brake torque bias (0.48 = rear biased, 0.64 = front biased). */
	UFUNCTION(BlueprintCallable, Category = "Apex|Brakes")
	void SetBrakeBias(float NewFrontBrakeBias);

	UFUNCTION(BlueprintPure, Category = "Apex|Brakes")
	float GetBrakeBias() const { return FrontBrakeBias; }

	/** Toggles ABS across all wheels. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Assists")
	void SetAllWheelsABSEnabled(bool bEnable);

	/** Toggles Traction Control across driven rear wheels. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Assists")
	void SetAllWheelsTractionControlEnabled(bool bEnable);

	/** Scales tire friction coefficient smoothly for dry vs wet asphalt conditions. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Weather")
	void SetWeatherGripScale(float NewGripScale);

	UFUNCTION(BlueprintPure, Category = "Apex|Weather")
	float GetWeatherGripScale() const { return WeatherGripScale; }

	/** Scales tire friction from compound choice, temperature, and tire wear (combined with weather grip). */
	UFUNCTION(BlueprintCallable, Category = "Apex|Tires")
	void SetTireWearGripScale(float NewTireGripScale);

	UFUNCTION(BlueprintPure, Category = "Apex|Tires")
	float GetTireWearGripScale() const { return TireWearGripScale; }

	/** Applies one of the selectable Formula car aero/powertrain specifications. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Car")
	void ApplyCarSpec(EApexCarSpecId SpecId);

	UFUNCTION(BlueprintPure, Category = "Apex|Car")
	EApexCarSpecId GetActiveCarSpec() const { return ActiveCarSpec; }

	UFUNCTION(BlueprintPure, Category = "Apex|Car")
	float GetBaseDragCoefficient() const { return BaseDragCoefficient; }

	UFUNCTION(BlueprintPure, Category = "Apex|Car")
	float GetBaseDownforceCoefficient() const { return BaseDownforceCoefficient; }

	/** Switches between sequential manual shifting and automatic shifting assist. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Transmission")
	void SetAutomaticShiftingEnabled(bool bEnable);

	/** Locks or unlocks vehicle launch inputs during pre-race grid countdown. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Racing")
	void SetRaceStartLocked(bool bLocked);

	UFUNCTION(BlueprintPure, Category = "Apex|Racing")
	bool IsRaceStartLocked() const { return bRaceStartLocked; }

	UFUNCTION(BlueprintPure, Category = "Apex|Telemetry")
	float GetSpeedKMH() const;

	UFUNCTION(BlueprintPure, Category = "Apex|Telemetry")
	FApexVehicleTelemetry GetVehicleTelemetry() const;

	/** Reads per-wheel steer angle, rolling spin angle, and suspension travel from Chaos physics. */
	UFUNCTION(BlueprintPure, Category = "Apex|Telemetry")
	bool GetWheelVisualStates(TArray<FApexWheelVisualState>& OutWheelStates) const;

protected:
	/** Base aerodynamic drag coefficient with DRS closed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Aero", meta = (ClampMin = "0.05"))
	float BaseDragCoefficient = 0.62f;

	/** Reduced drag coefficient with DRS wing flap open. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Aero", meta = (ClampMin = "0.05"))
	float DRSDragCoefficient = 0.42f;

	/** Base chassis downforce coefficient with DRS closed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Aero", meta = (ClampMin = "0.0"))
	float BaseDownforceCoefficient = 3.25f;

	/** Reduced chassis downforce coefficient with DRS open. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Aero", meta = (ClampMin = "0.0"))
	float DRSDownforceCoefficient = 2.40f;

	/** Realistic Formula 1 speed limits (km/h). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Powertrain", meta = (ClampMin = "100.0"))
	float MaxSpeedDRSClosedKMH = 332.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Powertrain", meta = (ClampMin = "120.0"))
	float MaxSpeedDRSOpenKMH = 352.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Powertrain", meta = (ClampMin = "20.0"))
	float MaxReverseSpeedKMH = 60.0f;

	/** Minimum forward speed (km/h) required to activate DRS. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Aero", meta = (ClampMin = "0.0"))
	float DRSMinimumSpeedKMH = 100.0f;

	/** Combined total brake torque capacity per wheel pair before bias split (Nm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Brakes", meta = (ClampMin = "500.0"))
	float TotalAxleBrakeTorque = 11200.0f;

	/** Fraction of braking torque sent to the front axle [0.48 .. 0.64]. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apex|Brakes", meta = (ClampMin = "0.48", ClampMax = "0.64"))
	float FrontBrakeBias = 0.57f;

private:
	void ConfigureFormulaChassisAndAero();
	void ConfigureFormulaPowertrain();
	void ConfigureFormulaSteeringAndInputs();
	void ApplyCurrentAeroCoefficients();
	void ReapplyCombinedWheelGrip();

	bool bDRSEnabled = false;
	bool bRaceStartLocked = false;
	float WeatherGripScale = 1.0f;
	float TireWearGripScale = 1.0f;
	EApexCarSpecId ActiveCarSpec = EApexCarSpecId::ApexV6Standard;
};
