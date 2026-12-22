#include "Graphics/ApexSkidMarkComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"

namespace
{
	const FName WheelBoneNames[4] =
	{
		TEXT("Wheel_FL"),
		TEXT("Wheel_FR"),
		TEXT("Wheel_RL"),
		TEXT("Wheel_RR")
	};
}

UApexSkidMarkComponent::UApexSkidMarkComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UApexSkidMarkComponent::BeginPlay()
{
	Super::BeginPlay();
	EnsureSkidMeshCreated();
}

void UApexSkidMarkComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (SkidMesh)
	{
		SkidMesh->DestroyComponent();
		SkidMesh = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void UApexSkidMarkComponent::EnsureSkidMeshCreated()
{
	if (SkidMesh)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	if (!SkidMarkMaterial)
	{
		SkidMarkMaterial = LoadObject<UMaterialInterface>(
			nullptr,
			TEXT("/Game/ApexVelocity/Materials/M_ApexSkidMark.M_ApexSkidMark"));
	}

	SkidMesh = NewObject<UProceduralMeshComponent>(Owner, TEXT("SkidMarkRibbonMesh"));
	SkidMesh->SetAbsolute(true, true, true);
	SkidMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SkidMesh->SetCastShadow(false);
	SkidMesh->RegisterComponent();
	SkidMesh->SetWorldLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);

	if (SkidMarkMaterial)
	{
		SkidMesh->SetMaterial(0, SkidMarkMaterial);
	}

	Vertices.SetNumZeroed(MaxSkidQuads * 4);
	Normals.Init(FVector::UpVector, MaxSkidQuads * 4);
	UVs.SetNumZeroed(MaxSkidQuads * 4);
	Colors.Init(FColor(12, 12, 14, 0), MaxSkidQuads * 4);
	Tangents.Init(FProcMeshTangent(FVector::ForwardVector, false), MaxSkidQuads * 4);
	Triangles.Reserve(MaxSkidQuads * 6);
	for (int32 q = 0; q < MaxSkidQuads; ++q)
	{
		const int32 Base = q * 4;
		Triangles.Add(Base + 0);
		Triangles.Add(Base + 1);
		Triangles.Add(Base + 2);
		Triangles.Add(Base + 0);
		Triangles.Add(Base + 2);
		Triangles.Add(Base + 3);
	}
}

void UApexSkidMarkComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const AApexFormulaVehicle* Vehicle = Cast<AApexFormulaVehicle>(GetOwner());
	const UApexVehicleMovementComponent* Movement = Vehicle ? Vehicle->GetApexMovement() : nullptr;
	const USkeletalMeshComponent* MeshComp = Vehicle ? Vehicle->GetMesh() : nullptr;
	if (!Vehicle || !Movement || !MeshComp)
	{
		return;
	}

	const FApexVehicleTelemetry Tele = Movement->GetVehicleTelemetry();
	const bool bHeavySlideOrLock =
		Tele.bWheelSlipping ||
		(Tele.Brake > 0.65f && Tele.SpeedKMH > 35.0f) ||
		(FMath::Abs(Tele.LateralG) > 2.25f && Tele.SpeedKMH > 55.0f);

	if (bHeavySlideOrLock && Tele.SpeedKMH > 15.0f)
	{
		if (!bBoneIndicesCached)
		{
			for (int32 w = 0; w < 4; ++w)
			{
				CachedWheelBoneIndices[w] = MeshComp->GetBoneIndex(WheelBoneNames[w]);
			}
			bBoneIndicesCached = true;
		}

		const float SlipStrength = FMath::Clamp(
			FMath::Max3(Tele.bWheelSlipping ? 0.85f : 0.0f, Tele.Brake * 0.8f, FMath::Abs(Tele.LateralG) / 2.8f),
			0.25f,
			1.0f);

		const FVector Fwd = Vehicle->GetActorForwardVector().GetSafeNormal2D();
		for (int32 w = 0; w < 4; ++w)
		{
			const int32 BoneIdx = CachedWheelBoneIndices[w];
			if (BoneIdx != INDEX_NONE)
			{
				const FVector WheelCenter = MeshComp->GetBoneTransform(BoneIdx).GetLocation();
				const FVector ContactPos = WheelCenter - FVector(0.0f, 0.0f, 34.2f);
				RecordWheelContactSkid(w, ContactPos, Fwd, SlipStrength);
			}
		}
	}
	else
	{
		for (int32 w = 0; w < 4; ++w)
		{
			EndSkidTrailForWheel(w);
		}
	}

	// Throttle GPU mesh uploads to ~15 Hz to eliminate per-frame hitching
	RebuildCooldownSeconds = FMath::Max(0.0f, RebuildCooldownSeconds - DeltaTime);
	if (bMeshDirty && RebuildCooldownSeconds <= 0.0f)
	{
		RebuildMeshSection();
		bMeshDirty = false;
		RebuildCooldownSeconds = 0.066f;
	}
}

void UApexSkidMarkComponent::RecordWheelContactSkid(int32 WheelIndex, const FVector& ContactWorldPos, const FVector& ForwardDir, float SlipIntensity)
{
	if (WheelIndex < 0 || WheelIndex >= 4 || SlipIntensity <= 0.1f)
	{
		return;
	}

	EnsureSkidMeshCreated();
	if (Vertices.Num() != MaxSkidQuads * 4)
	{
		return;
	}

	const FVector Fwd = ForwardDir.GetSafeNormal2D();
	if (Fwd.IsNearlyZero())
	{
		return;
	}

	const FVector Right = FVector::CrossProduct(FVector::UpVector, Fwd).GetSafeNormal();
	const float HalfW = (WheelIndex < 2) ? FrontTireHalfWidthCm : RearTireHalfWidthCm;
	const FVector GroundPos = ContactWorldPos + FVector(0.0f, 0.0f, 1.5f);
	const FVector CurLeft = GroundPos - Right * HalfW;
	const FVector CurRight = GroundPos + Right * HalfW;

	FWheelTrailState& Trail = WheelTrails[WheelIndex];
	if (!Trail.bHasPreviousPoint)
	{
		Trail.bHasPreviousPoint = true;
		Trail.PrevLeft = CurLeft;
		Trail.PrevRight = CurRight;
		Trail.PrevCenter = GroundPos;
		return;
	}

	if (FVector::DistSquared(Trail.PrevCenter, GroundPos) < (MinSegmentLengthCm * MinSegmentLengthCm))
	{
		return;
	}

	const int32 BaseV = WriteCursorQuad * 4;
	const uint8 Alpha = static_cast<uint8>(FMath::Clamp(SlipIntensity * 220.0f, 40.0f, 220.0f));
	const FColor MarkColor(12, 12, 14, Alpha);

	Vertices[BaseV + 0] = Trail.PrevLeft;
	Vertices[BaseV + 1] = CurLeft;
	Vertices[BaseV + 2] = CurRight;
	Vertices[BaseV + 3] = Trail.PrevRight;

	UVs[BaseV + 0] = FVector2D(0.0f, 0.0f);
	UVs[BaseV + 1] = FVector2D(0.0f, 1.0f);
	UVs[BaseV + 2] = FVector2D(1.0f, 1.0f);
	UVs[BaseV + 3] = FVector2D(1.0f, 0.0f);

	for (int32 k = 0; k < 4; ++k)
	{
		Normals[BaseV + k] = FVector::UpVector;
		Colors[BaseV + k] = MarkColor;
		Tangents[BaseV + k] = FProcMeshTangent(Fwd, false);
	}

	Trail.PrevLeft = CurLeft;
	Trail.PrevRight = CurRight;
	Trail.PrevCenter = GroundPos;

	WriteCursorQuad = (WriteCursorQuad + 1) % MaxSkidQuads;
	ActiveQuadCount = FMath::Min(MaxSkidQuads, ActiveQuadCount + 1);
	bMeshDirty = true;

	// Update immediately if called deterministically outside normal Tick
	if (!IsComponentTickEnabled())
	{
		RebuildMeshSection();
		bMeshDirty = false;
	}
}

void UApexSkidMarkComponent::EndSkidTrailForWheel(int32 WheelIndex)
{
	if (WheelIndex >= 0 && WheelIndex < 4)
	{
		WheelTrails[WheelIndex].bHasPreviousPoint = false;
	}
}

void UApexSkidMarkComponent::ClearAllSkidMarks()
{
	for (FWheelTrailState& Trail : WheelTrails)
	{
		Trail.bHasPreviousPoint = false;
	}
	WriteCursorQuad = 0;
	ActiveQuadCount = 0;
	if (SkidMesh)
	{
		SkidMesh->ClearAllMeshSections();
	}
	bMeshSectionCreated = false;
}

void UApexSkidMarkComponent::RebuildMeshSection()
{
	if (!SkidMesh || ActiveQuadCount <= 0)
	{
		return;
	}

	if (!bMeshSectionCreated)
	{
		SkidMesh->CreateMeshSection(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);
		if (SkidMarkMaterial)
		{
			SkidMesh->SetMaterial(0, SkidMarkMaterial);
		}
		bMeshSectionCreated = true;
	}
	else
	{
		SkidMesh->UpdateMeshSection(0, Vertices, Normals, UVs, Colors, Tangents);
	}
}
