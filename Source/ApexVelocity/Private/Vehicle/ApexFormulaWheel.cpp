#include "Vehicle/ApexFormulaWheel.h"

UApexFormulaWheelBase::UApexFormulaWheelBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Modern 18-inch Formula tire geometry (cm)
	WheelRadius = 36.0f;
	SuspensionAxis = FVector(0.0f, 0.0f, -1.0f);
	SuspensionForceOffset = FVector::ZeroVector;
	SuspensionMaxRaise = 6.5f;
	SuspensionMaxDrop = 6.5f;
	SuspensionDampingRatio = 0.65f;
	SuspensionSmoothing = 2;
	WheelLoadRatio = 0.85f;

	SlipThreshold = 80.0f;
	SkidThreshold = 80.0f;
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
	Curve->AddKey(2.5f, PeakLateralForceNewtons * 0.48f);
	Curve->AddKey(6.0f, PeakLateralForceNewtons * 0.90f);
	Curve->AddKey(9.5f, PeakLateralForceNewtons);
	Curve->AddKey(15.0f, PeakLateralForceNewtons * 0.88f);
	Curve->AddKey(25.0f, PeakLateralForceNewtons * 0.72f);
}

UApexFormulaFrontWheel::UApexFormulaFrontWheel(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AxleType = EAxleType::Front;
	WheelWidth = 30.5f;
	WheelMass = 10.5f;

	bAffectedBySteering = true;
	MaxSteerAngle = 34.0f;

	bAffectedByBrake = true;
	MaxBrakeTorque = 4200.0f;
	bAffectedByHandbrake = false;
	MaxHandBrakeTorque = 0.0f;
	bAffectedByEngine = false;

	CorneringStiffness = 1600.0f;
	FrictionForceMultiplier = 3.2f;
	SideSlipModifier = 1.0f;

	SpringRate = 320.0f;
	SpringPreload = 75.0f;
	RollbarScaling = 0.35f;

	ConfigureFormulaSlickSlipCurve(11000.0f);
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
	MaxBrakeTorque = 3300.0f;
	bAffectedByHandbrake = true;
	MaxHandBrakeTorque = 6000.0f;
	bAffectedByEngine = true;
	bTractionControlEnabled = true;

	CorneringStiffness = 1800.0f;
	FrictionForceMultiplier = 3.6f;
	SideSlipModifier = 1.0f;

	SpringRate = 360.0f;
	SpringPreload = 85.0f;
	RollbarScaling = 0.30f;

	ConfigureFormulaSlickSlipCurve(12500.0f);
}
