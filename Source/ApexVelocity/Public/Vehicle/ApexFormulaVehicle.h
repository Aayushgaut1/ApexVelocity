#pragma once

#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "InputActionValue.h"
#include "ApexFormulaVehicle.generated.h"

class UApexLapTimingComponent;
class UApexSkidMarkComponent;
class UApexTrackLimitsComponent;
class UApexVehicleMovementComponent;
class UApexVehicleVisualsComponent;
class UCameraComponent;
class USpringArmComponent;
class UInputMappingContext;
class UInputAction;

/**
 * Available camera perspectives for the Formula racing vehicle.
 */
UENUM(BlueprintType)
enum class EApexCameraMode : uint8
{
	TCam    UMETA(DisplayName = "Broadcast T-Cam"),
	Cockpit UMETA(DisplayName = "Cockpit / Halo"),
	Chase   UMETA(DisplayName = "Chase Camera"),
	Nose    UMETA(DisplayName = "Nose / Front Wing")
};

/**
 * Primary playable Formula racing vehicle for Apex Velocity.
 * Combines UApexVehicleMovementComponent (Chaos Vehicles + Formula aero/DRS/telemetry),
 * a 4-mode camera rig with rear-view toggle, and Enhanced Input bindings with runtime defaults.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API AApexFormulaVehicle : public AWheeledVehiclePawn
{
	GENERATED_BODY()

public:
	AApexFormulaVehicle(const FObjectInitializer& ObjectInitializer);

	virtual void Tick(float DeltaSeconds) override;
	virtual void NotifyControllerChanged() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	/** Returns the custom Formula vehicle movement component. */
	UFUNCTION(BlueprintPure, Category = "Apex|Vehicle")
	UApexVehicleMovementComponent* GetApexMovement() const;

	/** Returns the lap and sector timing component attached to this vehicle. */
	UFUNCTION(BlueprintPure, Category = "Apex|Timing")
	UApexLapTimingComponent* GetLapTimingComponent() const { return LapTimingComponent; }

	/** Returns the track limits steward component attached to this vehicle. */
	UFUNCTION(BlueprintPure, Category = "Apex|TrackLimits")
	UApexTrackLimitsComponent* GetTrackLimitsComponent() const { return TrackLimitsComponent; }

	/** Returns the Phase 7 vehicle detailing, livery, brake glow & Niagara VFX component. */
	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	UApexVehicleVisualsComponent* GetVehicleVisualsComponent() const { return VehicleVisualsComponent; }

	/** Returns the dynamic world-space tire skid ribbon component. */
	UFUNCTION(BlueprintPure, Category = "Apex|Graphics")
	UApexSkidMarkComponent* GetSkidMarkComponent() const { return SkidMarkComponent; }

	/** Switches to the next camera mode in EApexCameraMode order. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Camera")
	void CycleCameraMode();

	/** Activates a specific camera mode. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Camera")
	void SetCameraMode(EApexCameraMode NewMode);

	UFUNCTION(BlueprintPure, Category = "Apex|Camera")
	EApexCameraMode GetCameraMode() const { return CurrentCameraMode; }

	/** Resets the vehicle upright in place with zeroed velocity (testing/recovery helper). */
	UFUNCTION(BlueprintCallable, Category = "Apex|Vehicle")
	void ResetVehicleUpright();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Timing")
	TObjectPtr<UApexLapTimingComponent> LapTimingComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|TrackLimits")
	TObjectPtr<UApexTrackLimitsComponent> TrackLimitsComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Graphics")
	TObjectPtr<UApexVehicleVisualsComponent> VehicleVisualsComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Graphics")
	TObjectPtr<UApexSkidMarkComponent> SkidMarkComponent;

	// --- Camera Components ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Camera")
	TObjectPtr<USpringArmComponent> TCamSpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Camera")
	TObjectPtr<UCameraComponent> TCamCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Camera")
	TObjectPtr<UCameraComponent> CockpitCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Camera")
	TObjectPtr<USpringArmComponent> ChaseSpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Camera")
	TObjectPtr<UCameraComponent> ChaseCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Camera")
	TObjectPtr<UCameraComponent> NoseCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Apex|Camera")
	TObjectPtr<UCameraComponent> RearCamera;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|Camera")
	EApexCameraMode CurrentCameraMode = EApexCameraMode::TCam;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Camera")
	float ChaseBaseFOV = 82.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Camera")
	float ChaseMaxSpeedFOV = 96.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Camera")
	float ChaseMaxFOVSpeedKMH = 320.0f;

	// --- Enhanced Input Assets (Blueprint overridable; transient defaults created if unset) ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Input")
	TObjectPtr<UInputMappingContext> VehicleMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Input")
	TObjectPtr<UInputAction> ThrottleAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Input")
	TObjectPtr<UInputAction> BrakeAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Input")
	TObjectPtr<UInputAction> SteerAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Input")
	TObjectPtr<UInputAction> HandbrakeAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Input")
	TObjectPtr<UInputAction> GearUpAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Input")
	TObjectPtr<UInputAction> GearDownAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Input")
	TObjectPtr<UInputAction> CycleCameraAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Input")
	TObjectPtr<UInputAction> DRSAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Input")
	TObjectPtr<UInputAction> LookBackAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Input")
	TObjectPtr<UInputAction> ResetVehicleAction;

private:
	void ConfigureDefaultWheels();
	void SetupCameraRig();
	void EnsureRuntimeInputDefaults();
	void UpdateActiveCamera();
	void UpdateChaseCameraFOV(float DeltaSeconds);

	void HandleThrottle(const FInputActionValue& Value);
	void HandleBrake(const FInputActionValue& Value);
	void HandleSteer(const FInputActionValue& Value);
	void HandleHandbrakePressed(const FInputActionValue& Value);
	void HandleHandbrakeReleased(const FInputActionValue& Value);
	void HandleGearUpPressed(const FInputActionValue& Value);
	void HandleGearUpReleased(const FInputActionValue& Value);
	void HandleGearDownPressed(const FInputActionValue& Value);
	void HandleGearDownReleased(const FInputActionValue& Value);
	void HandleCycleCamera(const FInputActionValue& Value);
	void HandleToggleDRS(const FInputActionValue& Value);
	void HandleLookBackPressed(const FInputActionValue& Value);
	void HandleLookBackReleased(const FInputActionValue& Value);
	void HandleResetVehicle(const FInputActionValue& Value);

	bool bIsLookingBack = false;
};
