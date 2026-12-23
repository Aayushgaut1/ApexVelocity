#include "Graphics/ApexVehicleVisualsComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Expansion/ApexExpansionTypes.h"
#include "Expansion/ApexTireAndPitComponent.h"
#include "Graphics/ApexWeatherManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"

namespace
{
	struct FTeamLiveryPalette
	{
		FLinearColor Primary;
		FLinearColor Accent;
	};

	FTeamLiveryPalette GetTeamLiveryPalette(int32 TeamIndex)
	{
		static const FTeamLiveryPalette Palettes[] =
		{
			// 0: Mercedes-AMG Petronas (#44 — Obsidian Carbon + Silver + Petronas Teal)
			{ FLinearColor(0.048f, 0.052f, 0.062f, 1.0f), FLinearColor(0.02f, 0.78f, 0.68f, 1.0f) },
			// 1: Scuderia Ferrari (#16 — Rosso Corsa + Giallo Yellow)
			{ FLinearColor(0.78f, 0.03f, 0.04f, 1.0f),    FLinearColor(0.96f, 0.82f, 0.06f, 1.0f) },
			// 2: Oracle Red Bull Racing (#1 — Deep Navy + Racing Gold)
			{ FLinearColor(0.03f, 0.06f, 0.22f, 1.0f),    FLinearColor(0.95f, 0.74f, 0.04f, 1.0f) },
			// 3: McLaren F1 Team (#4 — Papaya Orange + Anthracite)
			{ FLinearColor(0.94f, 0.34f, 0.02f, 1.0f),    FLinearColor(0.08f, 0.72f, 0.94f, 1.0f) },
			// 4: Aston Martin Aramco (#14 — British Racing Green + Volt Lime)
			{ FLinearColor(0.02f, 0.28f, 0.16f, 1.0f),    FLinearColor(0.68f, 0.96f, 0.16f, 1.0f) },
			// 5: BWT Alpine F1 Team (#10 — Alpine Metallic Blue + BWT Pink)
			{ FLinearColor(0.04f, 0.34f, 0.78f, 1.0f),    FLinearColor(0.94f, 0.28f, 0.62f, 1.0f) },
			// 6: Williams Racing (#23 — Royal Williams Blue + Ice Cyan)
			{ FLinearColor(0.04f, 0.18f, 0.62f, 1.0f),    FLinearColor(0.08f, 0.78f, 0.96f, 1.0f) },
			// 7: Visa Cash App RB (#22 — Metallic Cobalt + Red/White)
			{ FLinearColor(0.06f, 0.22f, 0.72f, 1.0f),    FLinearColor(0.92f, 0.94f, 0.98f, 1.0f) },
			// 8: Kick Sauber (#77 — Carbon Black + Acid Neon Green)
			{ FLinearColor(0.04f, 0.045f, 0.052f, 1.0f),  FLinearColor(0.18f, 0.96f, 0.08f, 1.0f) },
			// 9: MoneyGram Haas (#20 — Crisp White + Crimson)
			{ FLinearColor(0.88f, 0.90f, 0.93f, 1.0f),    FLinearColor(0.82f, 0.04f, 0.06f, 1.0f) }
		};
		return Palettes[FMath::Abs(TeamIndex) % UE_ARRAY_COUNT(Palettes)];
	}

	FLinearColor GetTireCompoundColor(EApexTireCompound Compound)
	{
		switch (Compound)
		{
		case EApexTireCompound::Soft:   return FLinearColor(0.92f, 0.08f, 0.08f, 1.0f);
		case EApexTireCompound::Medium: return FLinearColor(0.96f, 0.80f, 0.06f, 1.0f);
		case EApexTireCompound::Hard:   return FLinearColor(0.92f, 0.94f, 0.97f, 1.0f);
		case EApexTireCompound::Wet:    return FLinearColor(0.08f, 0.56f, 0.98f, 1.0f);
		}
		return FLinearColor(0.92f, 0.94f, 0.97f, 1.0f);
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

	const bool bHasSkeletalAsset = (RootSkel->GetSkinnedAsset() != nullptr);
	if (bHasSkeletalAsset)
	{
		RootSkel->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		RootSkel->SetRenderInMainPass(false);
		RootSkel->SetRenderInDepthPass(false);
		RootSkel->SetCastShadow(false);
		RootSkel->bCastHiddenShadow = false;
		RootSkel->bAffectDistanceFieldLighting = false;
		RootSkel->bAffectDynamicIndirectLighting = false;
		RootSkel->bVisibleInRayTracing = false;
	}

	// Dynamic sprung chassis visual pivot (subtle heave / pitch / cornering roll)
	ChassisVisualPivot = NewObject<USceneComponent>(Vehicle, TEXT("ChassisVisualPivot"));
	ChassisVisualPivot->SetupAttachment(RootSkel);
	ChassisVisualPivot->SetRelativeLocation(FVector::ZeroVector);
	ChassisVisualPivot->SetRelativeRotation(FRotator::ZeroRotator);
	ChassisVisualPivot->RegisterComponent();

	// Wheel Hubs (steer & suspension) + WheelVisualMeshes (rolling spin) + Steerable Brake Discs
	static const TCHAR* WheelBones[4] = { TEXT("Wheel_FL"), TEXT("Wheel_FR"), TEXT("Wheel_RL"), TEXT("Wheel_RR") };
	const FVector DefaultWheelOffsets[4] =
	{
		FVector(165.0f, -80.0f, 36.0f),
		FVector(165.0f,  80.0f, 36.0f),
		FVector(-155.0f, -82.0f, 36.0f),
		FVector(-155.0f,  82.0f, 36.0f)
	};
	const FVector WheelScales[4] =
	{
		FVector(1.0f, 1.0f, 1.0f),
		FVector(1.0f, 1.0f, 1.0f),
		FVector(1.04f, 1.32f, 1.04f),
		FVector(1.04f, 1.32f, 1.04f)
	};

	UStaticMesh* WheelMeshAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ApexVelocity/Meshes/SM_ApexFormulaWheel.SM_ApexFormulaWheel"));
	UStaticMesh* DiscAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ApexVelocity/Meshes/SM_ApexBrakeDisc.SM_ApexBrakeDisc"));
	UMaterialInterface* DiscMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ApexVelocity/Materials/M_ApexBrakeDiscGlow.M_ApexBrakeDiscGlow"));
	if (DiscMat)
	{
		BrakeHeatMID = UMaterialInstanceDynamic::Create(DiscMat, this);
		BrakeHeatMID->SetScalarParameterValue(TEXT("BrakeHeatGlow"), 0.0f);
	}
	UMaterialInterface* TireAccentMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ApexVelocity/Materials/M_ApexTireAccent.M_ApexTireAccent"));
	if (TireAccentMat)
	{
		WheelAccentMID = UMaterialInstanceDynamic::Create(TireAccentMat, this);
		WheelAccentMID->SetVectorParameterValue(TEXT("CompoundColor"), FLinearColor(0.92f, 0.94f, 0.97f, 1.0f));
	}

	WheelHubPivots.Reset();
	WheelHubBaseOffsets.Reset();
	WheelVisualMeshes.Reset();
	BrakeDiscMeshes.Reset();

	for (int32 i = 0; i < 4; ++i)
	{
		USceneComponent* HubPivot = NewObject<USceneComponent>(Vehicle, *FString::Printf(TEXT("WheelHubPivot_%d"), i));
		const bool bAttachToBone = bHasSkeletalAsset && (RootSkel->GetBoneIndex(FName(WheelBones[i])) != INDEX_NONE);
		if (bAttachToBone)
		{
			HubPivot->SetupAttachment(RootSkel, FName(WheelBones[i]));
			WheelHubBaseOffsets.Add(FVector::ZeroVector);
		}
		else
		{
			HubPivot->SetupAttachment(RootSkel);
			WheelHubBaseOffsets.Add(DefaultWheelOffsets[i]);
		}
		HubPivot->SetRelativeLocation(WheelHubBaseOffsets[i]);
		HubPivot->SetRelativeRotation(FRotator::ZeroRotator);
		HubPivot->RegisterComponent();
		WheelHubPivots.Add(HubPivot);

		const float MirrorYaw = (i == 1 || i == 3) ? 180.0f : 0.0f;

		UStaticMeshComponent* WheelComp = NewObject<UStaticMeshComponent>(Vehicle, *FString::Printf(TEXT("FormulaWheelVisual_%d"), i));
		WheelComp->SetupAttachment(HubPivot);
		WheelComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		WheelComp->SetGenerateOverlapEvents(false);
		WheelComp->SetRelativeLocation(FVector::ZeroVector);
		WheelComp->SetRelativeRotation(FRotator(0.0f, MirrorYaw, 0.0f));
		WheelComp->SetRelativeScale3D(WheelScales[i]);
		if (WheelMeshAsset)
		{
			WheelComp->SetStaticMesh(WheelMeshAsset);
		}
		if (WheelAccentMID)
		{
			WheelComp->SetMaterial(2, WheelAccentMID);
		}
		WheelComp->RegisterComponent();
		WheelVisualMeshes.Add(WheelComp);

		const float InboardY = (i == 0 || i == 2) ? 13.0f : -13.0f;
		UStaticMeshComponent* DiscComp = NewObject<UStaticMeshComponent>(Vehicle, *FString::Printf(TEXT("BrakeDiscMesh_%d"), i));
		DiscComp->SetupAttachment(HubPivot);
		DiscComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		DiscComp->SetGenerateOverlapEvents(false);
		DiscComp->SetRelativeLocation(FVector(0.0f, InboardY, 0.0f));
		DiscComp->SetRelativeRotation(FRotator(0.0f, MirrorYaw, 0.0f));
		if (DiscAsset)
		{
			DiscComp->SetStaticMesh(DiscAsset);
		}
		if (BrakeHeatMID)
		{
			DiscComp->SetMaterial(0, BrakeHeatMID);
		}
		DiscComp->SetCastShadow(false);
		DiscComp->bAffectDistanceFieldLighting = false;
		DiscComp->bAffectDynamicIndirectLighting = false;
		DiscComp->bVisibleInRayTracing = false;
		DiscComp->RegisterComponent();
		BrakeDiscMeshes.Add(DiscComp);
	}

	auto CreateChassisMesh = [Vehicle](USceneComponent* ParentComp, const TCHAR* CompName, UStaticMesh* MeshAsset, const FVector& RelLoc, const FRotator& RelRot = FRotator::ZeroRotator, const FVector& RelScale = FVector::OneVector) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(Vehicle, FName(CompName));
		Comp->SetupAttachment(ParentComp);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetGenerateOverlapEvents(false);
		Comp->SetRelativeLocation(RelLoc);
		Comp->SetRelativeRotation(RelRot);
		Comp->SetRelativeScale3D(RelScale);
		if (MeshAsset)
		{
			Comp->SetStaticMesh(MeshAsset);
		}
		Comp->RegisterComponent();
		return Comp;
	};

	UStaticMesh* BodyMeshAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ApexVelocity/Meshes/SM_ApexFormulaBody.SM_ApexFormulaBody"));
	ChassisBodyMesh = CreateChassisMesh(ChassisVisualPivot, TEXT("FormulaBodyworkMesh"), BodyMeshAsset, FVector::ZeroVector);

	// 8 Dynamically Articulated Double-Wishbone Suspension Arms (FL/FR/RL/RR x Upper/Lower)
	UStaticMesh* SuspArmAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ApexVelocity/Meshes/SM_ApexSuspensionArm.SM_ApexSuspensionArm"));
	SuspensionArmMeshes.Reset();
	SuspensionInboardMounts =
	{
		FVector( 152.0f, -19.0f, 38.0f), FVector( 172.0f, -17.0f, 25.0f), // FL Upper, Lower
		FVector( 152.0f,  19.0f, 38.0f), FVector( 172.0f,  17.0f, 25.0f), // FR Upper, Lower
		FVector(-146.0f, -21.0f, 36.0f), FVector(-166.0f, -19.0f, 24.0f), // RL Upper, Lower
		FVector(-146.0f,  21.0f, 36.0f), FVector(-166.0f,  19.0f, 24.0f)  // RR Upper, Lower
	};
	for (int32 ArmIdx = 0; ArmIdx < SuspensionInboardMounts.Num(); ++ArmIdx)
	{
		UStaticMeshComponent* ArmComp = CreateChassisMesh(
			ChassisVisualPivot,
			*FString::Printf(TEXT("SuspensionArm_%d"), ArmIdx),
			SuspArmAsset,
			SuspensionInboardMounts[ArmIdx]);
		ArmComp->SetCastShadow(false);
		ArmComp->bAffectDistanceFieldLighting = false;
		ArmComp->bAffectDynamicIndirectLighting = false;
		ArmComp->bVisibleInRayTracing = false;
		SuspensionArmMeshes.Add(ArmComp);
	}

	// Cockpit Formula Steering Wheel + Column Pivot (faces driver along -X, tilted -14 deg toward driver eyes)
	SteeringWheelPivot = NewObject<USceneComponent>(Vehicle, TEXT("SteeringWheelPivot"));
	SteeringWheelPivot->SetupAttachment(ChassisVisualPivot);
	SteeringWheelPivot->SetRelativeLocation(FVector(28.0f, 0.0f, 60.5f));
	SteeringWheelPivot->SetRelativeRotation(FRotator(-14.0f, 0.0f, 0.0f));
	SteeringWheelPivot->RegisterComponent();

	UStaticMesh* SteeringWheelAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ApexVelocity/Meshes/SM_ApexSteeringWheel.SM_ApexSteeringWheel"));
	SteeringWheelMesh = CreateChassisMesh(SteeringWheelPivot, TEXT("FormulaSteeringWheelMesh"), SteeringWheelAsset, FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.82f, 0.82f, 0.82f));
	SteeringWheelMesh->SetCastShadow(false);
	SteeringWheelMesh->bAffectDistanceFieldLighting = false;
	SteeringWheelMesh->bAffectDynamicIndirectLighting = false;
	if (UMaterialInterface* EmissiveMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ApexVelocity/Materials/M_ApexEmissiveLight.M_ApexEmissiveLight")))
	{
		SteeringLEDMID = UMaterialInstanceDynamic::Create(EmissiveMat, this);
		SteeringLEDMID->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(0.08f, 2.2f, 0.35f, 1.0f));
		SteeringLEDMID->SetScalarParameterValue(TEXT("EmissiveStrength"), 90.0f);
		if (SteeringWheelMesh && SteeringWheelMesh->GetNumMaterials() > 4)
		{
			SteeringWheelMesh->SetMaterial(4, SteeringLEDMID);
		}
	}

	// Sculpted F1 Driver Helmet seated inside open cockpit bay
	UStaticMesh* HelmetAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ApexVelocity/Meshes/SM_ApexDriverHelmet.SM_ApexDriverHelmet"));
	DriverHelmetMesh = CreateChassisMesh(ChassisVisualPivot, TEXT("DriverHelmetMesh"), HelmetAsset, FVector(-18.0f, 0.0f, 64.0f));

	UStaticMesh* FlapMeshAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ApexVelocity/Meshes/SM_ApexRearWingFlap.SM_ApexRearWingFlap"));
	RearWingFlapMesh = CreateChassisMesh(ChassisVisualPivot, TEXT("RearWingDRSFlapMesh"), FlapMeshAsset, FVector(-216.0f, 0.0f, 96.0f));

	// 6 Crisp Team Logo & Number Decal Plates (Both Sidepods, Engine Cover Flanks & Rear Wing Endplates)
	UStaticMesh* LogoPlateAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ApexVelocity/Meshes/SM_ApexLogoPlate.SM_ApexLogoPlate"));
	TeamLogoPlates.Reset();
	if (LogoPlateAsset)
	{
		struct FLogoPlacement { const TCHAR* Name; FVector Loc; FRotator Rot; FVector Scale; };
		const FLogoPlacement Placements[] =
		{
			{ TEXT("SidepodLogoL"),  FVector( -28.0f, -82.5f, 39.0f), FRotator(0.0f,   0.0f, 0.0f), FVector(0.84f, 1.0f, 0.56f) },
			{ TEXT("SidepodLogoR"),  FVector( -28.0f,  82.5f, 39.0f), FRotator(0.0f, 180.0f, 0.0f), FVector(0.84f, 1.0f, 0.56f) },
			{ TEXT("EngineLogoL"),   FVector(-114.0f, -26.5f, 58.0f), FRotator(0.0f,   0.0f, 0.0f), FVector(0.66f, 1.0f, 0.46f) },
			{ TEXT("EngineLogoR"),   FVector(-114.0f,  26.5f, 58.0f), FRotator(0.0f, 180.0f, 0.0f), FVector(0.66f, 1.0f, 0.46f) },
			{ TEXT("RearWingLogoL"), FVector(-214.0f, -55.4f, 70.0f), FRotator(0.0f,   0.0f, 0.0f), FVector(0.32f, 1.0f, 0.52f) },
			{ TEXT("RearWingLogoR"), FVector(-214.0f,  55.4f, 70.0f), FRotator(0.0f, 180.0f, 0.0f), FVector(0.32f, 1.0f, 0.52f) }
		};
		for (const FLogoPlacement& P : Placements)
		{
			UStaticMeshComponent* Plate = CreateChassisMesh(ChassisVisualPivot, P.Name, LogoPlateAsset, P.Loc, P.Rot, P.Scale);
			Plate->SetCastShadow(false);
			Plate->bAffectDistanceFieldLighting = false;
			Plate->bAffectDynamicIndirectLighting = false;
			TeamLogoPlates.Add(Plate);
		}
	}

	UStaticMesh* CubeAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	RearRainLightMesh = CreateChassisMesh(ChassisVisualPivot, TEXT("RearRainLightMesh"), CubeAsset, FVector(-232.0f, 0.0f, 34.0f), FRotator::ZeroRotator, FVector(0.06f, 0.14f, 0.10f));
	RearRainLightMesh->SetCastShadow(false);
	RearRainLightMesh->bAffectDistanceFieldLighting = false;
	RearRainLightMesh->bAffectDynamicIndirectLighting = false;

	// Emissive gear-shift exhaust flame cone tucked inside central titanium exhaust
	ExhaustFlameMesh = CreateChassisMesh(ChassisVisualPivot, TEXT("ExhaustFlameMesh"), CubeAsset, FVector(-230.0f, 0.0f, 39.0f), FRotator::ZeroRotator, FVector(0.01f, 0.01f, 0.01f));
	ExhaustFlameMesh->SetCastShadow(false);
	ExhaustFlameMesh->bAffectDistanceFieldLighting = false;
	ExhaustFlameMesh->bAffectDynamicIndirectLighting = false;
	ExhaustFlameMesh->SetVisibility(false);
	if (UMaterialInterface* FlameMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ApexVelocity/Materials/M_ApexExhaustFlame.M_ApexExhaustFlame")))
	{
		ExhaustFlameMesh->SetMaterial(0, FlameMat);
	}
	if (UMaterialInterface* EmissiveMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ApexVelocity/Materials/M_ApexEmissiveLight.M_ApexEmissiveLight")))
	{
		RainLightMID = UMaterialInstanceDynamic::Create(EmissiveMat, this);
		RainLightMID->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(1.0f, 0.02f, 0.02f, 1.0f));
		RainLightMID->SetScalarParameterValue(TEXT("EmissiveStrength"), 0.5f);
		RearRainLightMesh->SetMaterial(0, RainLightMID);
	}

	// Dynamic sparks point light beneath rear floor skid block
	SparksPointLight = NewObject<UPointLightComponent>(Vehicle, TEXT("FloorSparksLight"));
	SparksPointLight->SetupAttachment(ChassisVisualPivot);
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
	if (!AccentMID)
	{
		UMaterialInterface* AccentMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ApexVelocity/Materials/M_ApexCarAccent.M_ApexCarAccent"));
		if (AccentMat)
		{
			AccentMID = UMaterialInstanceDynamic::Create(AccentMat, this);
		}
	}

	const FTeamLiveryPalette Palette = GetTeamLiveryPalette(CurrentTeamIndex);
	if (LiveryMID)
	{
		LiveryMID->SetVectorParameterValue(TEXT("PrimaryColor"), Palette.Primary);
		ChassisBodyMesh->SetMaterial(0, LiveryMID);
		if (DriverHelmetMesh)
		{
			DriverHelmetMesh->SetMaterial(0, LiveryMID);
		}
		if (RearWingFlapMesh)
		{
			RearWingFlapMesh->SetMaterial(0, LiveryMID);
		}
	}
	if (AccentMID)
	{
		AccentMID->SetVectorParameterValue(TEXT("AccentColor"), Palette.Accent);
		if (ChassisBodyMesh->GetNumMaterials() > 3)
		{
			ChassisBodyMesh->SetMaterial(3, AccentMID);
		}
		if (RearWingFlapMesh && RearWingFlapMesh->GetNumMaterials() > 1)
		{
			RearWingFlapMesh->SetMaterial(1, AccentMID);
		}
	}

	// Bind crisp real F1 team logo & racing-number decal texture onto all 6 car plates
	const int32 LogoIdx = FMath::Abs(CurrentTeamIndex) % 10;
	if (!TeamLogoMID)
	{
		if (UMaterialInterface* LogoMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ApexVelocity/Materials/M_ApexTeamLogo.M_ApexTeamLogo")))
		{
			TeamLogoMID = UMaterialInstanceDynamic::Create(LogoMat, this);
		}
	}
	if (TeamLogoMID)
	{
		const FString LogoPath = FString::Printf(TEXT("/Game/ApexVelocity/Textures/T_ApexTeamLogo_%d.T_ApexTeamLogo_%d"), LogoIdx, LogoIdx);
		if (UTexture2D* LogoTex = LoadObject<UTexture2D>(nullptr, *LogoPath))
		{
			TeamLogoMID->SetTextureParameterValue(TEXT("LogoTex"), LogoTex);
		}
		for (UStaticMeshComponent* Plate : TeamLogoPlates)
		{
			if (Plate)
			{
				Plate->SetMaterial(0, TeamLogoMID);
			}
		}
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
	if (!bWeatherManagerSearched || !CachedWeatherManager.IsValid())
	{
		if (const UWorld* World = GetWorld())
		{
			bWeatherManagerSearched = true;
			for (TActorIterator<AApexWeatherManager> It(const_cast<UWorld*>(World)); It; ++It)
			{
				CachedWeatherManager = *It;
				break;
			}
		}
	}
	if (const AApexWeatherManager* Weather = CachedWeatherManager.Get())
	{
		Wetness = Weather->GetCurrentWetness();
	}

	if (Vehicle->GetLocalRole() == ROLE_SimulatedProxy)
	{
		UpdateVisualsFromState(
			Vehicle->GetReplicatedSpeedKMH(),
			Vehicle->GetReplicatedBrakeInput(),
			Vehicle->IsReplicatedDRSActive(),
			Vehicle->IsReplicatedWheelSlipping(),
			Wetness,
			DeltaTime,
			Vehicle->GetReplicatedSteerInput(),
			Vehicle->GetReplicatedNormalizedRPM());
	}
	else
	{
		const FApexVehicleTelemetry Tele = Movement->GetVehicleTelemetry();
		UpdateVisualsFromState(Tele.SpeedKMH, Tele.Brake, Tele.bDRSActive, Tele.bWheelSlipping, Wetness, DeltaTime, Tele.Steering, Tele.NormalizedRPM);
		ApplyWheelAndSteeringAnimations(Tele.SpeedKMH, Tele.Steering, Tele.NormalizedRPM, Tele.LateralG, Tele.LongitudinalG, DeltaTime);
	}

	if (DriverHelmetMesh)
	{
		const bool bShowHelmet = !(Vehicle->IsLocallyControlled() && Vehicle->GetCameraMode() == EApexCameraMode::Cockpit);
		if (DriverHelmetMesh->IsVisible() != bShowHelmet)
		{
			DriverHelmetMesh->SetVisibility(bShowHelmet);
		}
	}
}

void UApexVehicleVisualsComponent::UpdateVisualsFromState(
	float SpeedKMH,
	float BrakeInput,
	bool bDRSOpen,
	bool bWheelSlipping,
	float Wetness,
	float DeltaTime,
	float SteerInput,
	float NormalizedRPM)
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

	// 3. Rear ERS / Wet Weather Strobe Light (EV100 daylight HDR)
	RainLightBlinkTimer += FMath::Max(0.0f, DeltaTime);
	const bool bWetBlink = (Wetness > 0.15f) && (FMath::Fmod(RainLightBlinkTimer, 0.45f) < 0.225f);
	const float LightStrength = (BrakeInput > 0.1f) ? 140.0f : (bWetBlink ? 180.0f : 28.0f);
	if (RainLightMID)
	{
		RainLightMID->SetScalarParameterValue(TEXT("EmissiveStrength"), LightStrength);
	}

	// 4. Synchronize wheel/steering transforms when called standalone (outside TickComponent)
	if (SteerInput != 0.0f || SpeedKMH > 0.0f || NormalizedRPM > 0.0f)
	{
		ApplyWheelAndSteeringAnimations(SpeedKMH, SteerInput, NormalizedRPM, 0.0f, -BrakeInput * 1.4f, DeltaTime);
	}

	// 5. Niagara Tire Smoke, Floor Sparks & Rain Spray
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
		const AApexFormulaVehicle* OwnerVeh = Cast<AApexFormulaVehicle>(GetOwner());
		const bool bShowLight = bSparksActive && (!OwnerVeh || OwnerVeh->IsLocallyControlled());
		SparksPointLight->SetIntensity(bShowLight ? 1800.0f : 0.0f);
	}
}

void UApexVehicleVisualsComponent::ApplyWheelAndSteeringAnimations(
	float SpeedKMH,
	float SteerInput,
	float NormalizedRPM,
	float LateralG,
	float LongitudinalG,
	float DeltaTime)
{
	const AApexFormulaVehicle* Vehicle = Cast<AApexFormulaVehicle>(GetOwner());
	const UApexVehicleMovementComponent* Movement = Vehicle ? Vehicle->GetApexMovement() : nullptr;

	TArray<FApexWheelVisualState> PhysicsWheels;
	const bool bHasLivePhysics = Movement && Movement->GetWheelVisualStates(PhysicsWheels) && PhysicsWheels.Num() >= 4;

	if (!bHasLivePhysics && DeltaTime > 0.0f)
	{
		const float SpeedCmPerSec = (SpeedKMH / 0.036f);
		const float AngularDegPerSec = FMath::RadiansToDegrees(SpeedCmPerSec / 36.0f);
		SyntheticWheelSpinDeg = FMath::Fmod(SyntheticWheelSpinDeg - AngularDegPerSec * DeltaTime, 36000.0f);
	}

	// 1. Update 4 animated WheelHubs (suspension + front steering yaw) + WheelMeshes (spin) + BrakeDiscs (spin & steer)
	for (int32 i = 0; i < 4 && i < WheelHubPivots.Num(); ++i)
	{
		float SteerDeg = (i < 2) ? (SteerInput * 22.0f) : 0.0f;
		float SpinDeg = SyntheticWheelSpinDeg;
		float SuspCm = 0.0f;

		if (bHasLivePhysics)
		{
			SteerDeg = PhysicsWheels[i].SteerAngleDeg;
			SpinDeg = PhysicsWheels[i].RotationAngleDeg;
			SuspCm = FMath::Clamp(PhysicsWheels[i].SuspensionOffsetCm, -10.0f, 10.0f);
		}

		CachedWheelSteerDeg[i] = SteerDeg;
		CachedWheelSpinDeg[i] = SpinDeg;
		CachedWheelSuspCm[i] = SuspCm;

		if (USceneComponent* Hub = WheelHubPivots[i])
		{
			const FVector BaseLoc = WheelHubBaseOffsets.IsValidIndex(i) ? WheelHubBaseOffsets[i] : FVector::ZeroVector;
			Hub->SetRelativeLocation(BaseLoc + FVector(0.0f, 0.0f, SuspCm));
			Hub->SetRelativeRotation(FRotator(0.0f, SteerDeg, 0.0f));
		}

		const float MirrorYaw = (i == 1 || i == 3) ? 180.0f : 0.0f;
		const FRotator WheelRot = (FRotator(SpinDeg, 0.0f, 0.0f).Quaternion() * FRotator(0.0f, MirrorYaw, 0.0f).Quaternion()).Rotator();

		if (WheelVisualMeshes.IsValidIndex(i) && WheelVisualMeshes[i])
		{
			WheelVisualMeshes[i]->SetRelativeRotation(WheelRot);
		}
		if (BrakeDiscMeshes.IsValidIndex(i) && BrakeDiscMeshes[i])
		{
			BrakeDiscMeshes[i]->SetRelativeRotation(WheelRot);
		}
	}

	// 2. Cockpit F1 Steering Wheel rotation (mapped proportionally to front wheel steering angle, up to +/- 105 deg)
	const float ActiveFrontSteerDeg = bHasLivePhysics
		? 0.5f * (CachedWheelSteerDeg[0] + CachedWheelSteerDeg[1])
		: (SteerInput * 22.0f);
	const float SteerNormalized = FMath::Clamp(ActiveFrontSteerDeg / 22.0f, -1.0f, 1.0f);
	const float TargetWheelRoll = SteerNormalized * 105.0f;
	CurrentSteeringWheelRollDeg = (DeltaTime > 0.0f)
		? FMath::FInterpTo(CurrentSteeringWheelRollDeg, TargetWheelRoll, DeltaTime, 18.0f)
		: TargetWheelRoll;

	if (SteeringWheelMesh)
	{
		SteeringWheelMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, CurrentSteeringWheelRollDeg));
	}

	// 3. RPM Shift-Light Bar color modulation on Steering Wheel (EV100 daylight HDR)
	if (SteeringLEDMID)
	{
		const float RPMNorm = FMath::Clamp(NormalizedRPM, 0.0f, 1.0f);
		FLinearColor LEDColor(0.05f, 1.8f, 0.25f, 1.0f);
		float LEDStrength = 90.0f;
		if (RPMNorm >= 0.88f)
		{
			const bool bFlash = (FMath::Fmod(RainLightBlinkTimer, 0.14f) < 0.07f);
			LEDColor = bFlash ? FLinearColor(0.35f, 1.4f, 6.0f, 1.0f) : FLinearColor(4.5f, 0.15f, 1.2f, 1.0f);
			LEDStrength = 320.0f;
		}
		else if (RPMNorm >= 0.72f)
		{
			LEDColor = FLinearColor(3.6f, 0.18f, 0.04f, 1.0f);
			LEDStrength = 180.0f;
		}
		SteeringLEDMID->SetVectorParameterValue(TEXT("EmissiveColor"), LEDColor);
		SteeringLEDMID->SetScalarParameterValue(TEXT("EmissiveStrength"), LEDStrength);
	}

	// 4. Sprung chassis suspension pitch (brake dive / launch squat), cornering roll, curb heave & aero compression
	const float AvgFrontSusp = 0.5f * (CachedWheelSuspCm[0] + CachedWheelSuspCm[1]);
	const float AvgRearSusp = 0.5f * (CachedWheelSuspCm[2] + CachedWheelSuspCm[3]);
	const float AvgSusp = 0.5f * (AvgFrontSusp + AvgRearSusp);
	const float SpeedRatio = FMath::Clamp(SpeedKMH / 335.0f, 0.0f, 1.1f);
	const float AeroSquatCm = -2.2f * SpeedRatio * SpeedRatio;
	const float CurbPitchDeg = FMath::Clamp((AvgRearSusp - AvgFrontSusp) * 0.14f, -0.8f, 0.8f);
	const float PlankVibrationCm = (SpeedKMH > 255.0f)
		? (FMath::Sin(RainLightBlinkTimer * 68.0f) * 0.18f * FMath::Clamp((SpeedKMH - 255.0f) / 90.0f, 0.0f, 1.0f))
		: 0.0f;

	const float TargetRoll = FMath::Clamp(-LateralG * 0.42f - SteerNormalized * 0.55f, -1.5f, 1.5f);
	const float TargetPitch = FMath::Clamp(LongitudinalG * 0.48f + CurbPitchDeg - SpeedRatio * SpeedRatio * 0.45f, -1.6f, 1.4f);
	const float TargetHeave = FMath::Clamp(AeroSquatCm + AvgSusp * 0.25f + PlankVibrationCm, -3.2f, 2.0f);

	if (DeltaTime > 0.0f)
	{
		CurrentChassisRollDeg = FMath::FInterpTo(CurrentChassisRollDeg, TargetRoll, DeltaTime, 14.0f);
		CurrentChassisPitchDeg = FMath::FInterpTo(CurrentChassisPitchDeg, TargetPitch, DeltaTime, 14.0f);
		CurrentChassisHeaveCm = FMath::FInterpTo(CurrentChassisHeaveCm, TargetHeave, DeltaTime, 16.0f);
	}
	else
	{
		CurrentChassisRollDeg = TargetRoll;
		CurrentChassisPitchDeg = TargetPitch;
		CurrentChassisHeaveCm = TargetHeave;
	}

	if (ChassisVisualPivot)
	{
		ChassisVisualPivot->SetRelativeLocation(FVector(0.0f, 0.0f, CurrentChassisHeaveCm));
		ChassisVisualPivot->SetRelativeRotation(FRotator(CurrentChassisPitchDeg, 0.0f, CurrentChassisRollDeg));

		// 5. Real-time articulated double-wishbone suspension arms aimed at each live moving wheel hub!
		const FTransform ChassisWorldXf = ChassisVisualPivot->GetComponentTransform();
		for (int32 i = 0; i < 4 && i < WheelHubPivots.Num(); ++i)
		{
			if (!WheelHubPivots[i])
			{
				continue;
			}
			const FVector HubLocal = ChassisWorldXf.InverseTransformPosition(WheelHubPivots[i]->GetComponentLocation());
			const float InboardYShift = (i == 0 || i == 2) ? 11.0f : -11.0f;
			const FVector Targets[2] =
			{
				HubLocal + FVector(0.0f, InboardYShift, 6.0f),
				HubLocal + FVector(0.0f, InboardYShift, -7.5f)
			};
			for (int32 u = 0; u < 2; ++u)
			{
				const int32 ArmIdx = i * 2 + u;
				if (!SuspensionArmMeshes.IsValidIndex(ArmIdx) || !SuspensionArmMeshes[ArmIdx] || !SuspensionInboardMounts.IsValidIndex(ArmIdx))
				{
					continue;
				}
				const FVector Start = SuspensionInboardMounts[ArmIdx];
				const FVector Delta = Targets[u] - Start;
				const float Dist = Delta.Size();
				if (Dist > 2.0f)
				{
					SuspensionArmMeshes[ArmIdx]->SetRelativeLocation(Start);
					SuspensionArmMeshes[ArmIdx]->SetRelativeRotation(FRotationMatrix::MakeFromX(Delta / Dist).Rotator());
					SuspensionArmMeshes[ArmIdx]->SetRelativeScale3D(FVector(Dist / 100.0f, 1.0f, 1.0f));
				}
			}
		}
	}

	// 6. Sync P-Zero tire sidewall ring color with active compound (Soft/Medium/Hard/Wet)
	if (Vehicle && WheelAccentMID)
	{
		if (const UApexTireAndPitComponent* TirePit = Vehicle->GetTireAndPitComponent())
		{
			const int32 CompoundIdx = static_cast<int32>(TirePit->GetCurrentCompound());
			if (CompoundIdx != CachedTireCompoundIdx)
			{
				CachedTireCompoundIdx = CompoundIdx;
				WheelAccentMID->SetVectorParameterValue(TEXT("CompoundColor"), GetTireCompoundColor(TirePit->GetCurrentCompound()));
			}
		}
	}

	// 7. Driver helmet apex-look animation (turns head smoothly up to +/- 18 deg into corners!)
	if (DriverHelmetMesh)
	{
		const float TargetHelmetYaw = SteerNormalized * 18.0f;
		CurrentHelmetYawDeg = (DeltaTime > 0.0f)
			? FMath::FInterpTo(CurrentHelmetYawDeg, TargetHelmetYaw, DeltaTime, 10.0f)
			: TargetHelmetYaw;
		DriverHelmetMesh->SetRelativeRotation(FRotator(0.0f, CurrentHelmetYawDeg, 0.0f));
	}

	// 8. Exhaust flame pop animation on gear shift or high-RPM overrun
	if (ExhaustFlameMesh && Movement)
	{
		const int32 CurGear = Movement->GetCurrentGear();
		if (CurGear != LastObservedGear && CurGear >= 1 && SpeedKMH > 40.0f)
		{
			ExhaustFlameTimer = 0.095f;
		}
		LastObservedGear = CurGear;
		ExhaustFlameTimer = FMath::Max(0.0f, ExhaustFlameTimer - FMath::Max(0.0f, DeltaTime));
		const bool bShowFlame = (ExhaustFlameTimer > 0.0f);
		if (ExhaustFlameMesh->IsVisible() != bShowFlame)
		{
			ExhaustFlameMesh->SetVisibility(bShowFlame);
		}
		if (bShowFlame)
		{
			const float Alpha = ExhaustFlameTimer / 0.095f;
			ExhaustFlameMesh->SetRelativeScale3D(FVector(0.28f * Alpha + 0.08f, 0.065f, 0.065f));
		}
	}
}

float UApexVehicleVisualsComponent::GetWheelSteerAngleDeg(int32 WheelIndex) const
{
	return (WheelIndex >= 0 && WheelIndex < 4) ? CachedWheelSteerDeg[WheelIndex] : 0.0f;
}

float UApexVehicleVisualsComponent::GetWheelSpinAngleDeg(int32 WheelIndex) const
{
	return (WheelIndex >= 0 && WheelIndex < 4) ? CachedWheelSpinDeg[WheelIndex] : 0.0f;
}

float UApexVehicleVisualsComponent::GetWheelSuspensionOffsetCm(int32 WheelIndex) const
{
	return (WheelIndex >= 0 && WheelIndex < 4) ? CachedWheelSuspCm[WheelIndex] : 0.0f;
}
