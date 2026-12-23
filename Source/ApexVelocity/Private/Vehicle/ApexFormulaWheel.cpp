#include "Vehicle/ApexFormulaWheel.h"

UApexFormulaWheelBase::UApexFormulaWheelBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Modern 18-inch Formula tire geometry (cm)
	WheelRadius = 36.0f;
	SuspensionAxis = FVector(0.0f, 0.0f, -1.0f);
	SuspensionForceOffset = FVector::ZeroVector;
	SuspensionMaxRaise = 4.8f;
	SuspensionMaxDrop = 4.8f;
	SuspensionDampingRatio = 0.85f;
	SuspensionSmoothing = 2;
	WheelLoadRatio = 1.0f;

	SlipThreshold = 155.0f;
	SkidThreshold = 140.0f;
	MaxWheelspinRotation = 45.0f;

	bABSEnabled = true;
	bTractionControlEnabled = false;
	SweepShape = ESweepShape::Raycast;
	SweepType = ESweepType::SimpleSweep;
}

void UApexFormulaWheelBase::ConfigureFormulaSlickSlipCurve(float PeakLateralForceNewtons)
{
	FRichCurve* Curve = LateralSlipGraph.GetRichCurve();
	if (!Curve)
	{
		return;
	}

	Curve->Reset();
	// Slip angle (degrees) vs lateral cornering force (Newtons before friction circle clip)
	Curve->AddKey(0.0f, 0.0f);
	Curve->AddKey(2.0f, PeakLateralForceNewtons * 0.52f);
	Curve->AddKey(5.0f, PeakLateralForceNewtons * 0.92f);
	Curve->AddKey(7.5f, PeakLateralForceNewtons);
	Curve->AddKey(12.5f, PeakLateralForceNewtons * 0.89f);
	Curve->AddKey(22.0f, PeakLateralForceNewtons * 0.74f);
}

UApexFormulaFrontWheel::UApexFormulaFrontWheel(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AxleType = EAxleType::Front;
	WheelWidth = 30.5f;
	WheelMass = 10.5f;

	bAffectedBySteering = true;
	MaxSteerAngle = 22.0f;

	bAffectedByBrake = true;
	MaxBrakeTorque = 6384.0f;
	bAffectedByHandbrake = false;
	MaxHandBrakeTorque = 0.0f;
	bAffectedByEngine = false;

	CorneringStiffness = 4000.0f;
	FrictionForceMultiplier = 7.8f;
	SideSlipModifier = 1.0f;

	SpringRate = 660.0f;
	SpringPreload = 175.0f;
	RollbarScaling = 0.48f;

	ConfigureFormulaSlickSlipCurve(18500.0f);
}

UApexFormulaRearWheel::UApexFormulaRearWheel(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AxleType = EAxleType::Rear;
	WheelWidth = 40.5f;
	WheelMass = 12.5f;

	bAffectedBySteering = false;
	MaxSteerAngle = 0.0f;

	bAffectedByBrake = true;
	MaxBrakeTorque = 4816.0f;
	bAffectedByHandbrake = true;
	MaxHandBrakeTorque = 6000.0f;
	bAffectedByEngine = true;
	bTractionControlEnabled = true;

	CorneringStiffness = 4300.0f;
	FrictionForceMultiplier = 8.4f;
	SideSlipModifier = 1.0f;

	SpringRate = 720.0f;
	SpringPreload = 195.0f;
	RollbarScaling = 0.46f;

	ConfigureFormulaSlickSlipCurve(20500.0f);
}
