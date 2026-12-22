#include "Graphics/ApexWeatherManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "ProceduralMeshComponent.h"
#include "Track/ApexTrackSpline.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"

namespace
{
	void GetTargetsForWeather(EApexWeatherCondition Cond, float& OutWetness, float& OutRain)
	{
		switch (Cond)
		{
		case EApexWeatherCondition::Overcast:
			OutWetness = 0.12f;
			OutRain = 0.0f;
			break;
		case EApexWeatherCondition::LightRain:
			OutWetness = 0.55f;
			OutRain = 0.50f;
			break;
		case EApexWeatherCondition::HeavyRain:
			OutWetness = 1.00f;
			OutRain = 1.00f;
			break;
		case EApexWeatherCondition::Clear:
		default:
			OutWetness = 0.0f;
			OutRain = 0.0f;
			break;
		}
	}
}

AApexWeatherManager::AApexWeatherManager()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("WeatherRoot"));
	RootComponent = Root;

	RainPrecipitationNiagara = CreateDefaultSubobject<UNiagaraComponent>(TEXT("RainPrecipitationNiagara"));
	RainPrecipitationNiagara->SetupAttachment(Root);
	RainPrecipitationNiagara->SetAutoActivate(false);
}

void AApexWeatherManager::BeginPlay()
{
	Super::BeginPlay();

	WeatherMPC = LoadObject<UMaterialParameterCollection>(
		nullptr,
		TEXT("/Game/ApexVelocity/Materials/MPC_ApexWeather.MPC_ApexWeather"));

	if (RainPrecipitationNiagara && !RainPrecipitationNiagara->GetAsset())
	{
		if (UNiagaraSystem* RainSys = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/ApexVelocity/VFX/NS_RainPrecipitation.NS_RainPrecipitation")))
		{
			RainPrecipitationNiagara->SetAsset(RainSys);
		}
	}

	SetWeatherCondition(InitialWeather, 0.0f);
}

void AApexWeatherManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bDynamicWeatherEnabled && DynamicStageIntervalSeconds > 0.0f)
	{
		DynamicStageElapsedSeconds += FMath::Max(0.0f, DeltaSeconds);
		if (DynamicStageElapsedSeconds >= DynamicStageIntervalSeconds)
		{
			DynamicStageElapsedSeconds = 0.0f;
			AdvanceWeatherStage(8.0f);
		}
	}

	const bool bChanged = !FMath::IsNearlyEqual(CurrentWetness, TargetWetness, 0.002f)
		|| !FMath::IsNearlyEqual(CurrentRainIntensity, TargetRainIntensity, 0.002f);

	if (bChanged)
	{
		CurrentWetness = FMath::FInterpConstantTo(CurrentWetness, TargetWetness, DeltaSeconds, ActiveTransitionRate);
		CurrentRainIntensity = FMath::FInterpConstantTo(CurrentRainIntensity, TargetRainIntensity, DeltaSeconds, ActiveTransitionRate * 1.4f);
		ApplyWeatherOutputsToWorld();
	}

	// Keep Niagara rain envelope centered ahead of the active local camera/pawn
	if (RainPrecipitationNiagara && RainPrecipitationNiagara->IsActive())
	{
		if (const UWorld* World = GetWorld())
		{
			if (const APlayerController* PC = World->GetFirstPlayerController())
			{
				if (const APawn* PlayerPawn = PC->GetPawn())
				{
					const FVector Anchor = PlayerPawn->GetActorLocation() + PlayerPawn->GetActorForwardVector() * 700.0f + FVector(0.0f, 0.0f, 650.0f);
					RainPrecipitationNiagara->SetWorldLocation(Anchor);
				}
			}
		}
	}
}

void AApexWeatherManager::EnableDynamicWeatherCycle(bool bEnable, float StageIntervalSeconds)
{
	bDynamicWeatherEnabled = bEnable;
	DynamicStageIntervalSeconds = FMath::Max(1.0f, StageIntervalSeconds);
	DynamicStageElapsedSeconds = 0.0f;
}

void AApexWeatherManager::AdvanceWeatherStage(float TransitionSeconds)
{
	static const EApexWeatherCondition CycleOrder[] =
	{
		EApexWeatherCondition::Clear,
		EApexWeatherCondition::Overcast,
		EApexWeatherCondition::LightRain,
		EApexWeatherCondition::HeavyRain,
		EApexWeatherCondition::Overcast,
		EApexWeatherCondition::Clear
	};
	DynamicStageIndex = (DynamicStageIndex + 1) % UE_ARRAY_COUNT(CycleOrder);
	SetWeatherCondition(CycleOrder[DynamicStageIndex], TransitionSeconds);
}

void AApexWeatherManager::SetWeatherCondition(EApexWeatherCondition NewCondition, float TransitionSeconds)
{
	CurrentCondition = NewCondition;
	GetTargetsForWeather(NewCondition, TargetWetness, TargetRainIntensity);

	if (TransitionSeconds <= KINDA_SMALL_NUMBER)
	{
		CurrentWetness = TargetWetness;
		CurrentRainIntensity = TargetRainIntensity;
		ActiveTransitionRate = 1.0f;
	}
	else
	{
		ActiveTransitionRate = 1.0f / FMath::Max(0.2f, TransitionSeconds);
	}

	ApplyWeatherOutputsToWorld();
	OnWeatherUpdated.Broadcast(CurrentCondition, CurrentWetness, CurrentRainIntensity);
}

float AApexWeatherManager::GetWetTrackGripScale() const
{
	// Wet asphalt reduces peak Formula slick tire grip smoothly down to 0.85x in heavy rain
	return FMath::Lerp(1.0f, 0.85f, CurrentWetness);
}

void AApexWeatherManager::ApplyWeatherOutputsToWorld()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (WeatherMPC)
	{
		if (UMaterialParameterCollectionInstance* MPCInst = World->GetParameterCollectionInstance(WeatherMPC))
		{
			MPCInst->SetScalarParameterValue(TEXT("Wetness"), CurrentWetness);
			MPCInst->SetScalarParameterValue(TEXT("RainIntensity"), CurrentRainIntensity);
		}
	}

	if (RainPrecipitationNiagara)
	{
		if (CurrentRainIntensity > 0.05f && !RainPrecipitationNiagara->IsActive())
		{
			RainPrecipitationNiagara->Activate(true);
		}
		else if (CurrentRainIntensity <= 0.05f && RainPrecipitationNiagara->IsActive())
		{
			RainPrecipitationNiagara->Deactivate();
		}
	}

	// Modulate physical atmospheric sun (Lux for ExtendDefaultLuminanceRange=True) and fog density
	for (TActorIterator<ADirectionalLight> It(World); It; ++It)
	{
		if (UDirectionalLightComponent* LightComp = Cast<UDirectionalLightComponent>(It->GetLightComponent()))
		{
			const float TargetLux = FMath::Lerp(78000.0f, 24000.0f, FMath::Max(CurrentRainIntensity, CurrentWetness * 0.5f));
			LightComp->SetIntensity(TargetLux);
		}
		break;
	}

	for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
	{
		if (UExponentialHeightFogComponent* FogComp = It->GetComponent())
		{
			FogComp->SetFogDensity(FMath::Lerp(0.002f, 0.018f, FMath::Max(CurrentRainIntensity, CurrentWetness * 0.4f)));
		}
		break;
	}

	// Propagate wet track grip scale to all active vehicles and Wetness scalar to track materials
	for (TActorIterator<AApexTrackSpline> It(World); It; ++It)
	{
		if (UProceduralMeshComponent* TrackMeshComp = It->FindComponentByClass<UProceduralMeshComponent>())
		{
			for (int32 Sec = 0; Sec < TrackMeshComp->GetNumSections(); ++Sec)
			{
				UMaterialInterface* Mat = TrackMeshComp->GetMaterial(Sec);
				UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Mat);
				if (!MID && Mat)
				{
					MID = TrackMeshComp->CreateAndSetMaterialInstanceDynamic(Sec);
				}
				if (MID)
				{
					MID->SetScalarParameterValue(TEXT("Wetness"), CurrentWetness);
				}
			}
		}
	}

	const float GripScale = GetWetTrackGripScale();
	for (TActorIterator<AApexFormulaVehicle> It(World); It; ++It)
	{
		if (UApexVehicleMovementComponent* Movement = It->GetApexMovement())
		{
			Movement->SetWeatherGripScale(GripScale);
		}
	}
}
