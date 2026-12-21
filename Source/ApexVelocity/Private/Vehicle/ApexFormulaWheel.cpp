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
	WheelLoadRatio = 1.0f;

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
	MaxSteerAngle = 22.0f;

	bAffectedByBrake = true;
	MaxBrakeTorque = 5600.0f;
	bAffectedByHandbrake = false;
	MaxHandBrakeTorque = 0.0f;
	bAffectedByEngine = false;

	CorneringStiffness = 2000.0f;
	FrictionForceMultiplier = 6.0f;
	SideSlipModifier = 1.0f;

	SpringRate = 520.0f;
	SpringPreload = 150.0f;
	RollbarScaling = 0.40f;

	ConfigureFormulaSlickSlipCurve(14000.0f);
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
	MaxBrakeTorque = 4400.0f;
	bAffectedByHandbrake = true;
	MaxHandBrakeTorque = 6000.0f;
	bAffectedByEngine = true;
	bTractionControlEnabled = true;

	CorneringStiffness = 2300.0f;
	FrictionForceMultiplier = 6.8f;
	SideSlipModifier = 1.0f;

	SpringRate = 580.0f;
	SpringPreload = 170.0f;
	RollbarScaling = 0.35f;

	ConfigureFormulaSlickSlipCurve(16000.0f);
}
