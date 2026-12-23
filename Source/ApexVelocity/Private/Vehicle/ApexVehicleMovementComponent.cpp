#include "Vehicle/ApexVehicleMovementComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "Expansion/ApexCarCatalog.h"
#include "Expansion/ApexTireAndPitComponent.h"
#include "Vehicle/ApexFormulaWheel.h"

namespace
{
	constexpr float CmPerSecToKMH = 0.036f;
	constexpr float MinBrakeBias = 0.48f;
	constexpr float MaxBrakeBias = 0.64f;
	constexpr float DRSBrakeCancelThreshold = 0.05f;
	constexpr float DRSThrottleCancelThreshold = 0.35f;
}

UApexVehicleMovementComponent::UApexVehicleMovementComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bReverseAsBrake = true;
	bThrottleAsBrake = false;
	bRequiresControllerForInputs = true;

	bSuspensionEnabled = true;
	bWheelFrictionEnabled = true;
	bLegacyWheelFrictionPosition = true;
	bMechanicalSimEnabled = true;

	ConfigureFormulaChassisAndAero();
	ConfigureFormulaPowertrain();
	ConfigureFormulaSteeringAndInputs();
}

void UApexVehicleMovementComponent::ConfigureFormulaChassisAndAero()
{
	// Modern Formula car minimum weight & low central mass distribution (CG ~28 cm above ground)
	Mass = 798.0f;
	bEnableCenterOfMassOverride = true;
	CenterOfMassOverride = FVector(-10.0f, 0.0f, 28.0f);
	ChassisWidth = 200.0f;
	ChassisHeight = 95.0f;
	InertiaTensorScale = FVector(0.85f, 0.90f, 0.90f);

	DragCoefficient = BaseDragCoefficient;
	DownforceCoefficient = BaseDownforceCoefficient;

	// Use Chaos chassis speed-squared aero (DragCoefficient & DownforceCoefficient)
	// for clean, oscillation-free downforce and DRS state switching.
	Aerofoils.Reset();
}

void UApexVehicleMovementComponent::ConfigureFormulaPowertrain()
{
	bMechanicalSimEnabled = true;

	// High-revving Formula V6 Hybrid torque profile (4,200 - 15,000 RPM) calibrated for ~2.5s 0-100, ~335-355 km/h top speed
	EngineSetup.EngineIdleRPM = 4200.0f;
	EngineSetup.MaxRPM = 15000.0f;
	EngineSetup.MaxTorque = 880.0f;
	EngineSetup.EngineBrakeEffect = 0.25f;
	EngineSetup.EngineRevUpMOI = 0.60f;
	EngineSetup.EngineRevDownRate = 4800.0f;

	if (FRichCurve* TorqueCurve = EngineSetup.TorqueCurve.GetRichCurve())
	{
		TorqueCurve->Reset();
		TorqueCurve->AddKey(0.0f, 0.78f);
		TorqueCurve->AddKey(4500.0f, 0.92f);
		TorqueCurve->AddKey(8000.0f, 1.00f);
		TorqueCurve->AddKey(11500.0f, 1.00f);
		TorqueCurve->AddKey(13500.0f, 0.96f);
		TorqueCurve->AddKey(14600.0f, 0.88f);
		TorqueCurve->AddKey(15000.0f, 0.72f);
	}

	// Rear-wheel drive differential
	DifferentialSetup.DifferentialType = EVehicleDifferential::RearWheelDrive;
	DifferentialSetup.FrontRearSplit = 1.0f;

	// 8-speed seamless-shift sequential F1 transmission (G1 ~117 km/h -> G8 ~357 km/h)
	TransmissionSetup.bUseAutomaticGears = true;
	TransmissionSetup.bUseAutoReverse = true;
	TransmissionSetup.FinalRatio = 4.35f;
	TransmissionSetup.ForwardGearRatios = { 3.35f, 2.58f, 2.10f, 1.78f, 1.54f, 1.36f, 1.22f, 1.10f };
	TransmissionSetup.ReverseGearRatios = { 3.55f };
	TransmissionSetup.ChangeUpRPM = 13600.0f;
	TransmissionSetup.ChangeDownRPM = 8200.0f;
	TransmissionSetup.GearChangeTime = 0.025f;
	TransmissionSetup.TransmissionEfficiency = 0.96f;
}

void UApexVehicleMovementComponent::ConfigureFormulaSteeringAndInputs()
{
	SteeringSetup.SteeringType = ESteeringType::Ackermann;
	SteeringSetup.AngleRatio = 0.90f;

	if (FRichCurve* SteerCurve = SteeringSetup.SteeringCurve.GetRichCurve())
	{
		// Note: ChaosVehicles evaluates SteeringCurve vs speed in MPH
		// Handy, responsive F1 cornering: effortless hairpin & chicane turn-in, smooth 330+ km/h arcs
		SteerCurve->Reset();
		SteerCurve->AddKey(0.0f, 1.00f);
		SteerCurve->AddKey(35.0f, 0.80f);
		SteerCurve->AddKey(75.0f, 0.52f);
		SteerCurve->AddKey(120.0f, 0.34f);
		SteerCurve->AddKey(170.0f, 0.24f);
		SteerCurve->AddKey(220.0f, 0.18f);
	}

	// Quick, handy turn-in + crisp self-centering for keyboard & controller racing
	ThrottleInputRate.RiseRate = 10.0f;
	ThrottleInputRate.FallRate = 14.0f;
	ThrottleInputRate.InputCurveFunction = EInputFunctionType::LinearFunction;

	BrakeInputRate.RiseRate = 11.5f;
	BrakeInputRate.FallRate = 16.0f;
	BrakeInputRate.InputCurveFunction = EInputFunctionType::LinearFunction;

	SteeringInputRate.RiseRate = 6.2f;
	SteeringInputRate.FallRate = 13.0f;
	SteeringInputRate.InputCurveFunction = EInputFunctionType::LinearFunction;
}

bool UApexVehicleMovementComponent::CanCreateVehicle() const
{
	if (const USkinnedMeshComponent* SkinnedMesh = Cast<USkinnedMeshComponent>(GetMesh()))
	{
		if (SkinnedMesh->GetSkinnedAsset() == nullptr)
		{
			return false;
		}
	}

	return Super::CanCreateVehicle();
}

void UApexVehicleMovementComponent::SetRaceStartLocked(bool bLocked)
{
	if (bRaceStartLocked == bLocked)
	{
		return;
	}

	bRaceStartLocked = bLocked;
	if (!bRaceStartLocked)
	{
		SetHandbrakeInput(false);
		SetBrakeInput(0.0f);
	}
}

void UApexVehicleMovementComponent::PreTickGT(float DeltaTime)
{
	if (bRaceStartLocked)
	{
		SetThrottleInput(0.0f);
		SetBrakeInput(0.0f);
		SetHandbrakeInput(true);
		SetDRSEnabled(false);
		if (GetCurrentGear() < 1)
		{
			SetTargetGear(1, true);
		}
	}
	else
	{
		// Realistic Formula 1 electronic/aero speed limits (Pit limiter 80, Reverse 60, DRS closed 332, DRS open 352 km/h)
		const float SignedSpeedKMH = GetForwardSpeed() * CmPerSecToKMH;
		bool bPitLimiter = false;
		if (const AActor* Owner = GetOwner())
		{
			if (const UApexTireAndPitComponent* TirePit = Owner->FindComponentByClass<UApexTireAndPitComponent>())
			{
				bPitLimiter = TirePit->IsPitSpeedLimiterActive();
			}
		}

		if (SignedSpeedKMH >= 0.0f)
		{
			// Auto-recover forward gear immediately if throttle is applied while stuck in Neutral or slow Reverse
			if (RawThrottleInput > 0.15f && GetCurrentGear() <= 0 && SignedSpeedKMH < 25.0f)
			{
				SetHandbrakeInput(false);
				SetTargetGear(1, true);
			}

			const float SpeedCapKMH = bPitLimiter ? 80.0f : (bDRSEnabled ? MaxSpeedDRSOpenKMH : MaxSpeedDRSClosedKMH);
			if (SignedSpeedKMH > SpeedCapKMH - 8.0f && RawThrottleInput > 0.0f)
			{
				const float RampAlpha = FMath::GetMappedRangeValueClamped(
					FVector2D(SpeedCapKMH - 8.0f, SpeedCapKMH),
					FVector2D(1.0f, 0.0f),
					SignedSpeedKMH);
				SetThrottleInput(RawThrottleInput * RampAlpha);
			}
		}
		else if (FMath::Abs(SignedSpeedKMH) > MaxReverseSpeedKMH - 8.0f && RawBrakeInput > 0.0f && GetCurrentGear() < 0)
		{
			const float RevRamp = FMath::GetMappedRangeValueClamped(
				FVector2D(MaxReverseSpeedKMH - 8.0f, MaxReverseSpeedKMH),
				FVector2D(1.0f, 0.0f),
				FMath::Abs(SignedSpeedKMH));
			SetBrakeInput(RawBrakeInput * RevRamp);
		}
	}

	Super::PreTickGT(DeltaTime);

	if (bDRSEnabled)
	{
		const bool bBraking = RawBrakeInput > DRSBrakeCancelThreshold;
		const bool bOffThrottle = RawThrottleInput < DRSThrottleCancelThreshold;
		const bool bTooSlow = GetSpeedKMH() < DRSMinimumSpeedKMH;
		const bool bHardCorner = (GetSpeedKMH() > 170.0f && FMath::Abs(RawSteeringInput) > 0.42f);
		if (bBraking || bOffThrottle || bTooSlow || bHardCorner)
		{
			SetDRSEnabled(false);
		}
	}

	// Gentle high-speed yaw-stability assist: NEVER kills corner rotation while steering/braking!
	if (!bRaceStartLocked)
	{
		const float SpeedKMH = GetSpeedKMH();
		if (SpeedKMH > 95.0f)
		{
			if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(UpdatedComponent))
			{
				if (Prim->IsSimulatingPhysics())
				{
					FVector AngVelDeg = Prim->GetPhysicsAngularVelocityInDegrees();
					const float SpeedAlpha = FMath::Clamp((SpeedKMH - 95.0f) / 235.0f, 0.0f, 1.0f);
					// Only damp residual yaw gently when hands-off straight cruising (never while feathering a turn!)
					if (FMath::Abs(RawSteeringInput) < 0.02f && RawBrakeInput < 0.08f)
					{
						const float DampFactor = FMath::Lerp(0.97f, 0.91f, SpeedAlpha);
						AngVelDeg.Z *= DampFactor;
					}
					// Generous anti-spin clamp: plenty of sharp turn authority while blocking tank-slappers
					const float MaxYawDeg = FMath::Lerp(118.0f, 64.0f, SpeedAlpha);
					AngVelDeg.Z = FMath::Clamp(AngVelDeg.Z, -MaxYawDeg, MaxYawDeg);
					Prim->SetPhysicsAngularVelocityInDegrees(AngVelDeg);
				}
			}
		}
	}
}

void UApexVehicleMovementComponent::SetDRSEnabled(bool bEnable)
{
	const bool bShouldEnable = bEnable
		&& (GetSpeedKMH() >= DRSMinimumSpeedKMH)
		&& (RawBrakeInput <= DRSBrakeCancelThreshold);

	if (bDRSEnabled == bShouldEnable)
	{
		return;
	}

	bDRSEnabled = bShouldEnable;
	ApplyCurrentAeroCoefficients();
}

void UApexVehicleMovementComponent::ToggleDRS()
{
	SetDRSEnabled(!bDRSEnabled);
}

void UApexVehicleMovementComponent::ApplyCurrentAeroCoefficients()
{
	SetDragCoefficient(bDRSEnabled ? DRSDragCoefficient : BaseDragCoefficient);
	SetDownforceCoefficient(bDRSEnabled ? DRSDownforceCoefficient : BaseDownforceCoefficient);
}

void UApexVehicleMovementComponent::SetBrakeBias(float NewFrontBrakeBias)
{
	FrontBrakeBias = FMath::Clamp(NewFrontBrakeBias, MinBrakeBias, MaxBrakeBias);
	const float FrontTorque = TotalAxleBrakeTorque * FrontBrakeBias;
	const float RearTorque = TotalAxleBrakeTorque * (1.0f - FrontBrakeBias);

	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		if (const UChaosVehicleWheel* Wheel = Wheels[Index])
		{
			const float TargetTorque = (Wheel->AxleType == EAxleType::Front) ? FrontTorque : RearTorque;
			SetWheelMaxBrakeTorque(Index, TargetTorque);
		}
	}
}

void UApexVehicleMovementComponent::SetAllWheelsABSEnabled(bool bEnable)
{
	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		SetABSEnabled(Index, bEnable);
	}
}

void UApexVehicleMovementComponent::SetAllWheelsTractionControlEnabled(bool bEnable)
{
	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		if (const UChaosVehicleWheel* Wheel = Wheels[Index])
		{
			if (Wheel->bAffectedByEngine)
			{
				SetTractionControlEnabled(Index, bEnable);
			}
		}
	}
}

void UApexVehicleMovementComponent::SetWeatherGripScale(float NewGripScale)
{
	WeatherGripScale = FMath::Clamp(NewGripScale, 0.70f, 1.05f);
	ReapplyCombinedWheelGrip();
}

void UApexVehicleMovementComponent::SetTireWearGripScale(float NewTireGripScale)
{
	TireWearGripScale = FMath::Clamp(NewTireGripScale, 0.55f, 1.15f);
	ReapplyCombinedWheelGrip();
}

void UApexVehicleMovementComponent::ReapplyCombinedWheelGrip()
{
	const float Combined = FMath::Clamp(WeatherGripScale * TireWearGripScale, 0.50f, 1.20f);
	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		if (UChaosVehicleWheel* Wheel = Wheels[Index])
		{
			const float BaseFriction = (Wheel->AxleType == EAxleType::Front) ? 7.4f : 8.0f;
			Wheel->FrictionForceMultiplier = BaseFriction * Combined;
		}
	}
}

void UApexVehicleMovementComponent::ApplyCarSpec(EApexCarSpecId SpecId)
{
	const FApexCarSpecDefinition Spec = UApexCarCatalog::GetCarSpec(SpecId);
	ActiveCarSpec = SpecId;

	Mass = Spec.ChassisMassKg;
	BaseDragCoefficient = Spec.BaseDragCoefficient;
	DRSDragCoefficient = Spec.DRSDragCoefficient;
	BaseDownforceCoefficient = Spec.BaseDownforceCoefficient;
	DRSDownforceCoefficient = Spec.DRSDownforceCoefficient;
	EngineSetup.MaxTorque = Spec.PeakTorqueNm;
	ApplyCurrentAeroCoefficients();
}

void UApexVehicleMovementComponent::SetAutomaticShiftingEnabled(bool bEnable)
{
	SetUseAutomaticGears(bEnable);
}

float UApexVehicleMovementComponent::GetSpeedKMH() const
{
	return FMath::Abs(GetForwardSpeed()) * CmPerSecToKMH;
}

FApexVehicleTelemetry UApexVehicleMovementComponent::GetVehicleTelemetry() const
{
	FApexVehicleTelemetry Telemetry;
	Telemetry.SpeedKMH = GetSpeedKMH();
	Telemetry.SpeedMPH = FMath::Abs(GetForwardSpeedMPH());
	Telemetry.EngineRPM = GetEngineRotationSpeed();
	Telemetry.MaxRPM = FMath::Max(1.0f, GetEngineMaxRotationSpeed());
	Telemetry.NormalizedRPM = FMath::Clamp(Telemetry.EngineRPM / Telemetry.MaxRPM, 0.0f, 1.0f);
	Telemetry.CurrentGear = GetCurrentGear();
	Telemetry.Throttle = RawThrottleInput;
	Telemetry.Brake = RawBrakeInput;
	Telemetry.Steering = RawSteeringInput;
	Telemetry.LateralG = VehicleState.LocalGForce.Y;
	Telemetry.LongitudinalG = VehicleState.LocalGForce.X;
	Telemetry.bDRSActive = bDRSEnabled;

	const int32 WheelCount = GetNumWheels();
	for (int32 Index = 0; Index < WheelCount; ++Index)
	{
		const FWheelStatus& Status = GetWheelState(Index);
		Telemetry.bABSActive |= Status.bABSActivated;
		Telemetry.bWheelSlipping |= (Status.bIsSlipping || Status.bIsSkidding);
	}

	if (const FPhysicsVehicleOutput* Output = PVehicleOutput.Get())
	{
		if (Output->Wheels.Num() > 0)
		{
			Telemetry.FrontSteerAngleDeg = Output->Wheels[0].SteeringAngle;
		}
	}

	return Telemetry;
}

bool UApexVehicleMovementComponent::GetWheelVisualStates(TArray<FApexWheelVisualState>& OutWheelStates) const
{
	OutWheelStates.Reset();

	const FPhysicsVehicleOutput* Output = PVehicleOutput.Get();
	const int32 WheelCount = Output ? FMath::Min(GetNumWheels(), Output->Wheels.Num()) : 0;
	if (WheelCount <= 0)
	{
		return false;
	}

	OutWheelStates.SetNum(WheelCount);
	for (int32 Index = 0; Index < WheelCount; ++Index)
	{
		const FWheelsOutput& WheelOut = Output->Wheels[Index];
		FApexWheelVisualState& Visual = OutWheelStates[Index];
		Visual.SteerAngleDeg = WheelOut.SteeringAngle;
		Visual.RotationAngleDeg = -FMath::RadiansToDegrees(WheelOut.AngularPosition);
		Visual.AngularVelocity = WheelOut.AngularVelocity;
		Visual.SuspensionOffsetCm = WheelOut.SuspensionOffset;
		Visual.bInContact = WheelOut.InContact;
	}

	return true;
}
