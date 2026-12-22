#include "Expansion/ApexTireAndPitComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Expansion/ApexCarCatalog.h"
#include "Graphics/ApexWeatherManager.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"

namespace
{
	float GetCompoundWearRatePerSec(EApexTireCompound Compound)
	{
		switch (Compound)
		{
		case EApexTireCompound::Soft:   return 0.42f;
		case EApexTireCompound::Medium: return 0.24f;
		case EApexTireCompound::Hard:   return 0.14f;
		case EApexTireCompound::Wet:    return 0.28f;
		default:                        return 0.24f;
		}
	}
}

UApexTireAndPitComponent::UApexTireAndPitComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

FString UApexTireAndPitComponent::GetCompoundShortLabel(EApexTireCompound Compound)
{
	switch (Compound)
	{
	case EApexTireCompound::Soft:   return TEXT("S");
	case EApexTireCompound::Medium: return TEXT("M");
	case EApexTireCompound::Hard:   return TEXT("H");
	case EApexTireCompound::Wet:    return TEXT("W");
	default:                        return TEXT("M");
	}
}

float UApexTireAndPitComponent::ComputeCompoundGripForWetness(EApexTireCompound Compound, float Wetness)
{
	const float W = FMath::Clamp(Wetness, 0.0f, 1.0f);
	switch (Compound)
	{
	case EApexTireCompound::Soft:   return FMath::Lerp(1.08f, 0.72f, W);
	case EApexTireCompound::Medium: return FMath::Lerp(1.00f, 0.75f, W);
	case EApexTireCompound::Hard:   return FMath::Lerp(0.94f, 0.70f, W);
	case EApexTireCompound::Wet:    return FMath::Lerp(0.86f, 1.12f, W);
	default:                        return 1.00f;
	}
}

void UApexTireAndPitComponent::FitTireCompound(EApexTireCompound NewCompound)
{
	CurrentCompound = NewCompound;
	TireHealthPct = 100.0f;
	TireTemperatureC = 82.0f;
	PushGripToVehicleMovement();
}

void UApexTireAndPitComponent::RequestPitStop(EApexTireCompound TargetCompound)
{
	NextPitCompound = TargetCompound;
	bPitStopRequested = true;
}

void UApexTireAndPitComponent::BeginPitStop()
{
	if (bIsInPitStop)
	{
		return;
	}
	bIsInPitStop = true;
	bPitSpeedLimiterActive = true;
	PitStopRemainingSeconds = PitStopDurationSeconds;

	if (const AApexFormulaVehicle* Vehicle = Cast<AApexFormulaVehicle>(GetOwner()))
	{
		if (UApexVehicleMovementComponent* Move = Vehicle->GetApexMovement())
		{
			Move->SetThrottleInput(0.0f);
			Move->SetBrakeInput(1.0f);
			Move->SetHandbrakeInput(true);
		}
	}
}

void UApexTireAndPitComponent::CompletePitStop()
{
	bIsInPitStop = false;
	bPitStopRequested = false;
	bPitSpeedLimiterActive = false;
	PitStopRemainingSeconds = 0.0f;
	++PitStopsCompleted;
	FitTireCompound(NextPitCompound);

	if (const AApexFormulaVehicle* Vehicle = Cast<AApexFormulaVehicle>(GetOwner()))
	{
		if (UApexVehicleMovementComponent* Move = Vehicle->GetApexMovement())
		{
			Move->SetHandbrakeInput(false);
			Move->SetBrakeInput(0.0f);
		}
	}

	OnPitStopCompleted.Broadcast(CurrentCompound);
}

void UApexTireAndPitComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const AApexFormulaVehicle* Vehicle = Cast<AApexFormulaVehicle>(GetOwner());
	UApexVehicleMovementComponent* Move = Vehicle ? Vehicle->GetApexMovement() : nullptr;
	if (!Vehicle || !Move)
	{
		return;
	}

	if (bIsInPitStop)
	{
		Move->SetThrottleInput(0.0f);
		Move->SetBrakeInput(1.0f);
		Move->SetHandbrakeInput(true);
		PitStopRemainingSeconds -= DeltaTime;
		if (PitStopRemainingSeconds <= 0.0f)
		{
			CompletePitStop();
		}
		return;
	}

	const FApexVehicleTelemetry Tele = Move->GetVehicleTelemetry();
	if (bPitSpeedLimiterActive && Tele.SpeedKMH > PitSpeedLimitKMH)
	{
		Move->SetThrottleInput(0.0f);
		Move->SetBrakeInput(FMath::Clamp((Tele.SpeedKMH - PitSpeedLimitKMH) * 0.08f, 0.1f, 0.8f));
	}

	float Wetness = 0.0f;
	if (const UWorld* World = GetWorld())
	{
		for (TActorIterator<AApexWeatherManager> It(const_cast<UWorld*>(World)); It; ++It)
		{
			Wetness = It->GetCurrentWetness();
			break;
		}
	}

	SimulateTireStep(Tele.SpeedKMH, Tele.LateralG, Wetness, DeltaTime);
}

void UApexTireAndPitComponent::SimulateTireStep(float SpeedKMH, float LateralG, float Wetness, float DeltaSeconds)
{
	if (DeltaSeconds <= 0.0f)
	{
		return;
	}

	float SpecWearMult = 1.0f;
	if (const AApexFormulaVehicle* Vehicle = Cast<AApexFormulaVehicle>(GetOwner()))
	{
		if (const UApexVehicleMovementComponent* Move = Vehicle->GetApexMovement())
		{
			SpecWearMult = UApexCarCatalog::GetCarSpec(Move->GetActiveCarSpec()).TireWearMultiplier;
		}
	}

	const float LoadFactor = FMath::Clamp(SpeedKMH / 220.0f, 0.0f, 1.4f) + FMath::Abs(LateralG) * 0.45f;
	const float BaseWear = GetCompoundWearRatePerSec(CurrentCompound) * SpecWearMult * LoadFactor;
	TireHealthPct = FMath::Clamp(TireHealthPct - BaseWear * DeltaSeconds, 0.0f, 100.0f);

	// Thermal window: optimal 85..105 C, cooling toward ambient (28 C dry, 20 C wet) when slow
	const float AmbientC = FMath::Lerp(28.0f, 20.0f, FMath::Clamp(Wetness, 0.0f, 1.0f));
	const float TargetTempC = AmbientC + LoadFactor * 44.0f;
	TireTemperatureC = FMath::FInterpTo(TireTemperatureC, TargetTempC, DeltaSeconds, 0.25f);

	float ThermalGrip = 1.0f;
	if (TireTemperatureC < 75.0f)
	{
		ThermalGrip = FMath::Lerp(0.88f, 1.00f, FMath::Clamp((TireTemperatureC - 25.0f) / 50.0f, 0.0f, 1.0f));
	}
	else if (TireTemperatureC > 108.0f)
	{
		ThermalGrip = FMath::Lerp(1.00f, 0.86f, FMath::Clamp((TireTemperatureC - 108.0f) / 30.0f, 0.0f, 1.0f));
	}

	const float WearGrip = FMath::Lerp(0.68f, 1.00f, FMath::Pow(TireHealthPct * 0.01f, 0.6f));
	const float CompoundGrip = ComputeCompoundGripForWetness(CurrentCompound, Wetness);
	CurrentGripMultiplier = FMath::Clamp(CompoundGrip * WearGrip * ThermalGrip, 0.55f, 1.15f);

	PushGripToVehicleMovement();
}

void UApexTireAndPitComponent::PushGripToVehicleMovement()
{
	if (const AApexFormulaVehicle* Vehicle = Cast<AApexFormulaVehicle>(GetOwner()))
	{
		if (UApexVehicleMovementComponent* Move = Vehicle->GetApexMovement())
		{
			Move->SetTireWearGripScale(CurrentGripMultiplier);
		}
	}
}
