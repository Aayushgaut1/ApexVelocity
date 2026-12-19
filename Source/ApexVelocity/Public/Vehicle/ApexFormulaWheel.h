#pragma once

#include "CoreMinimal.h"
#include "ChaosVehicleWheel.h"
#include "ApexFormulaWheel.generated.h"

/**
 * Base wheel configuration for Apex Velocity Formula racing tires.
 * Provides shared slick-tire slip curves and pushrod suspension helpers.
 */
UCLASS(Abstract, BlueprintType, Blueprintable)
class APEXVELOCITY_API UApexFormulaWheelBase : public UChaosVehicleWheel
{
	GENERATED_BODY()

public:
	UApexFormulaWheelBase(const FObjectInitializer& ObjectInitializer);

protected:
	/** Configures a Formula racing slick lateral slip curve (Newtons vs slip angle degrees) on LateralSlipGraph. */
	void ConfigureFormulaSlickSlipCurve(float PeakLateralForceNewtons);
};

/**
 * Front Formula wheel (305mm wide, steerable, high front brake bias, unpowered).
 */
UCLASS(BlueprintType, Blueprintable)
class APEXVELOCITY_API UApexFormulaFrontWheel : public UApexFormulaWheelBase
{
	GENERATED_BODY()

public:
	UApexFormulaFrontWheel(const FObjectInitializer& ObjectInitializer);
};

/**
 * Rear Formula wheel (405mm wide, engine-driven, rear brake + handbrake).
 */
UCLASS(BlueprintType, Blueprintable)
class APEXVELOCITY_API UApexFormulaRearWheel : public UApexFormulaWheelBase
{
	GENERATED_BODY()

public:
	UApexFormulaRearWheel(const FObjectInitializer& ObjectInitializer);
};
