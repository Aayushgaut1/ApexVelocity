#include "Graphics/ApexVehicleVisualsComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Graphics/ApexWeatherManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"

namespace
{
	FLinearColor GetTeamLiveryColor(int32 TeamIndex)
	{
		static const FLinearColor TeamColors[] =
		{
			FLinearColor(0.76f, 0.03f, 0.05f, 1.0f), // 0: Apex Scuderia Crimson
			FLinearColor(0.02f, 0.58f, 0.78f, 1.0f), // 1: Volt Teal / Cyan
			FLinearColor(0.02f, 0.24f, 0.14f, 1.0f), // 2: British Racing Emerald
			FLinearColor(0.92f, 0.34f, 0.02f, 1.0f), // 3: Solar Papaya Orange
			FLinearColor(0.04f, 0.14f, 0.58f, 1.0f), // 4: Royal Cobalt Blue
			FLinearColor(0.68f, 0.71f, 0.76f, 1.0f)  // 5: Silver Arrow Metallic
		};
		return TeamColors[FMath::Abs(TeamIndex) % UE_ARRAY_COUNT(TeamColors)];
	}
}

UApexVehicleVisualsComponent::UApexVehicleVisualsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UApexVehicleVisualsComponent::BeginPlay()
{
	Super::BeginPlay();
	BuildVisualAttachments();
	ApplyTeamLivery(CurrentTeamIndex);
}

void UApexVehicleVisualsComponent::BuildVisualAttachments()
{
	if (bAttachmentsBuilt)
	{
		return;
	}

	AApexFormulaVehicle* Vehicle = Cast<AApexFormulaVehicle>(GetOwner());
	USkeletalMeshComponent* RootSkel = Vehicle ? Vehicle->GetMesh() : nullptr;
	if (!Vehicle || !RootSkel)
	{
		return;
	}

	if (UMaterialInterface* TireRubberMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ApexVelocity/Materials/M_ApexTireRubber.M_ApexTireRubber")))
	{
		RootSkel->SetMaterial(0, TireRubberMat);
	}

	// Attach sculpted 24-segment Pirelli tire + metallic multi-spoke rim meshes to the 4 animated Chaos wheel bones
	if (RootSkel->GetSkinnedAsset())
	{
		if (UStaticMesh* WheelMeshAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ApexVelocity/Meshes/SM_ApexFormulaWheel.SM_ApexFormulaWheel")))
		{
			RootSkel->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			RootSkel->SetRenderInMainPass(false);

			static const TCHAR* WheelBones[4] = { TEXT("Wheel_FL"), TEXT("Wheel_FR"), TEXT("Wheel_RL"), TEXT("Wheel_RR") };
			const FVector WheelScales[4] =
			{
				FVector(1.0f, 1.0f, 1.0f),
				FVector(1.0f, 1.0f, 1.0f),
				FVector(1.04f, 1.32f, 1.04f),
				FVector(1.04f, 1.32f, 1.04f)
			};
			const FRotator WheelRotations[4] =
			{
				FRotator(0.0f, 0.0f, 0.0f),
				FRotator(0.0f, 180.0f, 0.0f),
				FRotator(0.0f, 0.0f, 0.0f),
				FRotator(0.0f, 180.0f, 0.0f)
			};

			for (int32 i = 0; i < 4; ++i)
			{
				UStaticMeshComponent* WheelComp = NewObject<UStaticMeshComponent>(Vehicle, *FString::Printf(TEXT("FormulaWheelVisual_%d"), i));
				WheelComp->SetupAttachment(RootSkel, FName(WheelBones[i]));
				WheelComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				WheelComp->SetGenerateOverlapEvents(false);
				WheelComp->SetRelativeLocation(FVector::ZeroVector);
				WheelComp->SetRelativeRotation(WheelRotations[i]);
				WheelComp->SetRelativeScale3D(WheelScales[i]);
				WheelComp->SetStaticMesh(WheelMeshAsset);
				WheelComp->RegisterComponent();
				WheelVisualMeshes.Add(WheelComp);
			}
		}
	}

	auto CreateAttachedMesh = [Vehicle, RootSkel](const TCHAR* CompName, UStaticMesh* MeshAsset, const FVector& RelLoc, const FVector& RelScale = FVector::OneVector) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(Vehicle, FName(CompName));
		Comp->SetupAttachment(RootSkel);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetGenerateOverlapEvents(false);
		Comp->SetRelativeLocation(RelLoc);
		Comp->SetRelativeScale3D(RelScale);
		if (MeshAsset)
		{
			Comp->SetStaticMesh(MeshAsset);
		}
		Comp->RegisterComponent();
		return Comp;
	};

	UStaticMesh* BodyMeshAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ApexVelocity/Meshes/SM_ApexFormulaBody.SM_ApexFormulaBody"));
	ChassisBodyMesh = CreateAttachedMesh(TEXT("FormulaBodyworkMesh"), BodyMeshAsset, FVector::ZeroVector);

	UStaticMesh* FlapMeshAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ApexVelocity/Meshes/SM_ApexRearWingFlap.SM_ApexRearWingFlap"));
	RearWingFlapMesh = CreateAttachedMesh(TEXT("RearWingDRSFlapMesh"), FlapMeshAsset, FVector(-216.0f, 0.0f, 96.0f));

	UStaticMesh* CubeAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	RearRainLightMesh = CreateAttachedMesh(TEXT("RearRainLightMesh"), CubeAsset, FVector(-232.0f, 0.0f, 34.0f), FVector(0.06f, 0.14f, 0.10f));
	if (UMaterialInterface* EmissiveMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ApexVelocity/Materials/M_ApexEmissiveLight.M_ApexEmissiveLight")))
	{
		RainLightMID = UMaterialInstanceDynamic::Create(EmissiveMat, this);
		RainLightMID->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(1.0f, 0.02f, 0.02f, 1.0f));
		RainLightMID->SetScalarParameterValue(TEXT("EmissiveStrength"), 0.5f);
		RearRainLightMesh->SetMaterial(0, RainLightMID);
	}

	// 4 glowing brake disc rotors tucked inside wheel wells
	UStaticMesh* DiscAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ApexVelocity/Meshes/SM_ApexBrakeDisc.SM_ApexBrakeDisc"));
	UMaterialInterface* DiscMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ApexVelocity/Materials/M_ApexBrakeDiscGlow.M_ApexBrakeDiscGlow"));
	if (DiscMat)
	{
		BrakeHeatMID = UMaterialInstanceDynamic::Create(DiscMat, this);
		BrakeHeatMID->SetScalarParameterValue(TEXT("BrakeHeatGlow"), 0.0f);
	}

	const FVector DiscOffsets[4] =
	{
		FVector(165.0f, -66.0f, 36.0f),
		FVector(165.0f,  66.0f, 36.0f),
		FVector(-155.0f, -66.0f, 36.0f),
		FVector(-155.0f,  66.0f, 36.0f)
	};
	for (int32 i = 0; i < 4; ++i)
	{
		UStaticMeshComponent* DiscComp = CreateAttachedMesh(
			*FString::Printf(TEXT("BrakeDiscMesh_%d"), i),
			DiscAsset,
			DiscOffsets[i]);
		if (BrakeHeatMID)
		{
			DiscComp->SetMaterial(0, BrakeHeatMID);
		}
		BrakeDiscMeshes.Add(DiscComp);
	}

	// Dynamic sparks point light beneath rear floor skid block
	SparksPointLight = NewObject<UPointLightComponent>(Vehicle, TEXT("FloorSparksLight"));
	SparksPointLight->SetupAttachment(RootSkel);
	SparksPointLight->SetRelativeLocation(FVector(-160.0f, 0.0f, 14.0f));
	SparksPointLight->SetLightColor(FLinearColor(1.0f, 0.58f, 0.14f, 1.0f));
	SparksPointLight->SetIntensity(0.0f);
	SparksPointLight->SetAttenuationRadius(320.0f);
	SparksPointLight->SetCastShadows(false);
	SparksPointLight->RegisterComponent();

	// Niagara vehicle emitters
	auto CreateNiagara = [Vehicle, RootSkel](const TCHAR* CompName, const TCHAR* AssetPath, const FVector& RelLoc) -> UNiagaraComponent*
	{
		UNiagaraComponent* Comp = NewObject<UNiagaraComponent>(Vehicle, FName(CompName));
		Comp->SetupAttachment(RootSkel);
		Comp->SetRelativeLocation(RelLoc);
		Comp->SetAutoActivate(false);
		if (UNiagaraSystem* Sys = LoadObject<UNiagaraSystem>(nullptr, AssetPath))
		{
			Comp->SetAsset(Sys);
		}
		Comp->RegisterComponent();
		Comp->DeactivateImmediate();
		return Comp;
	};

	TireSmokeLeftNiagara = CreateNiagara(TEXT("TireSmokeLeftVFX"), TEXT("/Game/ApexVelocity/VFX/NS_TireSmoke.NS_TireSmoke"), FVector(-155.0f, -82.0f, 14.0f));
	TireSmokeRightNiagara = CreateNiagara(TEXT("TireSmokeRightVFX"), TEXT("/Game/ApexVelocity/VFX/NS_TireSmoke.NS_TireSmoke"), FVector(-155.0f, 82.0f, 14.0f));
	FloorSparksNiagara = CreateNiagara(TEXT("FloorSparksVFX"), TEXT("/Game/ApexVelocity/VFX/NS_FloorSparks.NS_FloorSparks"), FVector(-175.0f, 0.0f, 12.0f));
	RainSprayNiagara = CreateNiagara(TEXT("RainSprayVFX"), TEXT("/Game/ApexVelocity/VFX/NS_RainSpray.NS_RainSpray"), FVector(-220.0f, 0.0f, 28.0f));

	bAttachmentsBuilt = true;
}

void UApexVehicleVisualsComponent::ApplyTeamLivery(int32 TeamIndex)
{
	CurrentTeamIndex = FMath::Max(0, TeamIndex);
	BuildVisualAttachments();

	if (!ChassisBodyMesh)
	{
		return;
	}

	if (!LiveryMID)
	{
		UMaterialInterface* LiveryMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ApexVelocity/Materials/M_ApexCarLivery.M_ApexCarLivery"));
		if (LiveryMat)
		{
			LiveryMID = UMaterialInstanceDynamic::Create(LiveryMat, this);
		}
	}

	if (LiveryMID)
	{
		LiveryMID->SetVectorParameterValue(TEXT("PrimaryColor"), GetTeamLiveryColor(CurrentTeamIndex));
		ChassisBodyMesh->SetMaterial(0, LiveryMID);
	}
}

void UApexVehicleVisualsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const AApexFormulaVehicle* Vehicle = Cast<AApexFormulaVehicle>(GetOwner());
	const UApexVehicleMovementComponent* Movement = Vehicle ? Vehicle->GetApexMovement() : nullptr;
	if (!Vehicle || !Movement)
	{
		return;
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

	const FApexVehicleTelemetry Tele = Movement->GetVehicleTelemetry();
	UpdateVisualsFromState(Tele.SpeedKMH, Tele.Brake, Tele.bDRSActive, Tele.bWheelSlipping, Wetness, DeltaTime);
}

void UApexVehicleVisualsComponent::UpdateVisualsFromState(
	float SpeedKMH,
	float BrakeInput,
	bool bDRSOpen,
	bool bWheelSlipping,
	float Wetness,
	float DeltaTime)
{
	BuildVisualAttachments();

	// 1. Animated DRS Rear Wing Flap (0 deg closed -> +24 deg pitched open)
	const float TargetFlapPitch = bDRSOpen ? 24.0f : 0.0f;
	CurrentDRSFlapAngleDeg = (DeltaTime > 0.0f)
		? FMath::FInterpTo(CurrentDRSFlapAngleDeg, TargetFlapPitch, DeltaTime, 16.0f)
		: TargetFlapPitch;

	if (RearWingFlapMesh)
	{
		RearWingFlapMesh->SetRelativeRotation(FRotator(CurrentDRSFlapAngleDeg, 0.0f, 0.0f));
	}

	// 2. Carbon Brake Disc Thermal Glow
	const float HeatTarget = FMath::Clamp(BrakeInput * FMath::Clamp(SpeedKMH / 160.0f, 0.0f, 1.0f), 0.0f, 1.0f);
	const float InterpRate = (HeatTarget > BrakeHeatLevel) ? 6.5f : 1.8f;
	BrakeHeatLevel = (DeltaTime > 0.0f)
		? FMath::FInterpTo(BrakeHeatLevel, HeatTarget, DeltaTime, InterpRate)
		: HeatTarget;

	if (BrakeHeatMID)
	{
		BrakeHeatMID->SetScalarParameterValue(TEXT("BrakeHeatGlow"), BrakeHeatLevel);
	}

	// 3. Rear ERS / Wet Weather Strobe Light
	RainLightBlinkTimer += FMath::Max(0.0f, DeltaTime);
	const bool bWetBlink = (Wetness > 0.15f) && (FMath::Fmod(RainLightBlinkTimer, 0.45f) < 0.225f);
	const float LightStrength = (BrakeInput > 0.1f) ? 8.0f : (bWetBlink ? 10.0f : 0.4f);
	if (RainLightMID)
	{
		RainLightMID->SetScalarParameterValue(TEXT("EmissiveStrength"), LightStrength);
	}

	// 4. Niagara Tire Smoke, Floor Sparks & Rain Spray
	auto ToggleVFX = [](UNiagaraComponent* Comp, bool bShouldBeActive)
	{
		if (!Comp)
		{
			return;
		}
		if (bShouldBeActive && !Comp->IsActive())
		{
			Comp->Activate(true);
		}
		else if (!bShouldBeActive && Comp->IsActive())
		{
			Comp->Deactivate();
		}
	};

	bTireSmokeActive = bWheelSlipping && SpeedKMH > 18.0f && Wetness < 0.35f;
	bSparksActive = SpeedKMH > 205.0f;
	bRainSprayActive = Wetness > 0.15f && SpeedKMH > 55.0f;

	ToggleVFX(TireSmokeLeftNiagara, bTireSmokeActive);
	ToggleVFX(TireSmokeRightNiagara, bTireSmokeActive);
	ToggleVFX(FloorSparksNiagara, bSparksActive);
	ToggleVFX(RainSprayNiagara, bRainSprayActive);

	if (SparksPointLight)
	{
		SparksPointLight->SetIntensity(bSparksActive ? 2200.0f : 0.0f);
	}
}
