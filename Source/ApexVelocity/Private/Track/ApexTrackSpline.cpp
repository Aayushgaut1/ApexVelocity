#include "Track/ApexTrackSpline.h"
#include "Components/SplineComponent.h"
#include "Expansion/ApexCircuitCatalog.h"
#include "KismetProceduralMeshLibrary.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	struct FTrackSampleFrame
	{
		FVector Location;
		FVector Forward;
		FVector Right;
		FVector Up;
		float DistanceCm;
	};

	struct FRibbonSectionBuffer
	{
		TArray<FVector> Vertices;
		TArray<int32> Triangles;
		TArray<FVector> Normals;
		TArray<FVector2D> UVs;
		TArray<FColor> Colors;
		TArray<FProcMeshTangent> Tangents;

		void AddQuadStrip(
			const FVector& PrevA, const FVector& PrevB,
			const FVector& CurA, const FVector& CurB,
			const FVector& Normal, const FVector& TangentDir,
			float PrevV, float CurV, const FColor& ColorA, const FColor& ColorB)
		{
			const int32 BaseIdx = Vertices.Num();
			Vertices.Add(PrevA);
			Vertices.Add(CurA);
			Vertices.Add(CurB);
			Vertices.Add(PrevB);

			for (int32 i = 0; i < 4; ++i)
			{
				Normals.Add(Normal);
				Tangents.Add(FProcMeshTangent(TangentDir, false));
			}

			UVs.Add(FVector2D(0.0f, PrevV));
			UVs.Add(FVector2D(0.0f, CurV));
			UVs.Add(FVector2D(1.0f, CurV));
			UVs.Add(FVector2D(1.0f, PrevV));

			Colors.Add(ColorA);
			Colors.Add(ColorA);
			Colors.Add(ColorB);
			Colors.Add(ColorB);

			UKismetProceduralMeshLibrary::ConvertQuadToTriangles(Triangles, BaseIdx + 0, BaseIdx + 3, BaseIdx + 2, BaseIdx + 1);
		}
	};

	float WrapSplineDistance(float Distance, float TotalLength)
	{
		if (TotalLength <= KINDA_SMALL_NUMBER)
		{
			return 0.0f;
		}
		float Wrapped = FMath::Fmod(Distance, TotalLength);
		if (Wrapped < 0.0f)
		{
			Wrapped += TotalLength;
		}
		return Wrapped;
	}
}

AApexTrackSpline::AApexTrackSpline()
{
	PrimaryActorTick.bCanEverTick = false;

	TrackSpline = CreateDefaultSubobject<USplineComponent>(TEXT("TrackSpline"));
	RootComponent = TrackSpline;
	TrackSpline->SetClosedLoop(true);
	TrackSpline->SetMobility(EComponentMobility::Movable);

	TrackMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("TrackMesh"));
	TrackMesh->SetupAttachment(TrackSpline);
	TrackMesh->bUseComplexAsSimpleCollision = true;
	TrackMesh->SetCollisionProfileName(TEXT("BlockAll"));
	TrackMesh->SetMobility(EComponentMobility::Movable);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultTrackMat(
		TEXT("/Game/ApexVelocity/Materials/M_TrackVertexColor.M_TrackVertexColor"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> AsphaltMat(
		TEXT("/Game/ApexVelocity/Materials/M_ApexAsphalt.M_ApexAsphalt"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RunoffMat(
		TEXT("/Game/ApexVelocity/Materials/M_ApexRunoff.M_ApexRunoff"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BarrierMat(
		TEXT("/Game/ApexVelocity/Materials/M_ApexSponsorBarrier.M_ApexSponsorBarrier"));

	if (DefaultTrackMat.Succeeded())
	{
		CurbMaterial = DefaultTrackMat.Object;
		AsphaltMaterial = DefaultTrackMat.Object;
		RunoffMaterial = DefaultTrackMat.Object;
		BarrierMaterial = DefaultTrackMat.Object;
	}
	if (AsphaltMat.Succeeded()) { AsphaltMaterial = AsphaltMat.Object; }
	if (RunoffMat.Succeeded())  { RunoffMaterial = RunoffMat.Object; }
	if (BarrierMat.Succeeded()) { BarrierMaterial = BarrierMat.Object; }

	InitializeDefaultCircuitSpline();
}

void AApexTrackSpline::InitializeDefaultCircuitSpline()
{
	if (!TrackSpline)
	{
		return;
	}

	// ~1.65 km closed-loop Formula test circuit (coordinates in cm; 100 cm = 1 m)
	// Start/Finish at (0,0,0) heading +X along a 450m main straight into Turn 1 hairpin.
	const TArray<FVector> ControlPoints =
	{
		FVector(0.0f,      0.0f,     0.0f),     // Start/Finish
		FVector(24000.0f,  0.0f,     0.0f),     // Main straight mid
		FVector(44000.0f,  0.0f,     0.0f),     // Turn 1 braking zone
		FVector(52000.0f,  5500.0f,  150.0f),   // Turn 1 hairpin apex (right)
		FVector(46000.0f,  14000.0f, 300.0f),   // Turn 1 exit climb
		FVector(31000.0f,  15500.0f, 350.0f),   // Turn 2 left
		FVector(22000.0f,  24000.0f, 250.0f),   // Turn 3 right esses
		FVector(12000.0f,  18500.0f, 150.0f),   // Turn 4 left
		FVector(-2000.0f,  24000.0f, 100.0f),   // Fast back sweeper entry
		FVector(-18000.0f, 20000.0f, 50.0f),    // Turn 5-6 sweeper apex
		FVector(-24000.0f, 9000.0f,  0.0f),     // Chicane entry
		FVector(-16500.0f, 2500.0f,  0.0f),     // Final corner entry
		FVector(-11000.0f, 0.0f,     0.0f)      // Main straight exit
	};

	TrackSpline->ClearSplinePoints(false);
	for (int32 Index = 0; Index < ControlPoints.Num(); ++Index)
	{
		TrackSpline->AddSplinePoint(ControlPoints[Index], ESplineCoordinateSpace::Local, false);
	}
	TrackSpline->SetClosedLoop(true, false);
	TrackSpline->UpdateSpline();
}

void AApexTrackSpline::LoadCircuitLayout(EApexCircuitId CircuitId)
{
	if (!TrackSpline)
	{
		return;
	}

	const FApexCircuitDefinition Def = UApexCircuitCatalog::GetCircuitDefinition(CircuitId);
	if (Def.ControlPoints.Num() < 4)
	{
		return;
	}

	ActiveCircuitId = CircuitId;
	TrackSpline->ClearSplinePoints(false);
	for (const FVector& Pt : Def.ControlPoints)
	{
		TrackSpline->AddSplinePoint(Pt, ESplineCoordinateSpace::Local, false);
	}
	TrackSpline->SetClosedLoop(true, false);
	TrackSpline->UpdateSpline();
	BuildTrackGeometry();
}

void AApexTrackSpline::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildTrackGeometry();
}

void AApexTrackSpline::BeginPlay()
{
	Super::BeginPlay();
	BuildTrackGeometry();
}

void AApexTrackSpline::BuildTrackGeometry()
{
	if (!TrackSpline || !TrackMesh)
	{
		return;
	}

	TrackSpline->SetMobility(EComponentMobility::Movable);
	TrackMesh->SetMobility(EComponentMobility::Movable);
	TrackSpline->UpdateSpline();
	const float TotalLength = TrackSpline->GetSplineLength();
	if (TotalLength <= SampleStepCm)
	{
		return;
	}

	const int32 NumSegments = FMath::Max(16, FMath::CeilToInt(TotalLength / SampleStepCm));
	const float StepLen = TotalLength / static_cast<float>(NumSegments);

	TArray<FTrackSampleFrame> Frames;
	Frames.Reserve(NumSegments + 1);
	for (int32 i = 0; i <= NumSegments; ++i)
	{
		const float Dist = (i == NumSegments) ? 0.0f : i * StepLen;
		FTrackSampleFrame Frame;
		Frame.Location = TrackSpline->GetLocationAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::Local);
		Frame.Forward = TrackSpline->GetDirectionAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::Local).GetSafeNormal();
		Frame.Up = TrackSpline->GetUpVectorAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::Local).GetSafeNormal();
		Frame.Right = FVector::CrossProduct(Frame.Up, Frame.Forward).GetSafeNormal();
		Frame.DistanceCm = i * StepLen;
		Frames.Add(Frame);
	}

	FRibbonSectionBuffer AsphaltBuf;
	FRibbonSectionBuffer CurbBuf;
	FRibbonSectionBuffer RunoffBuf;
	FRibbonSectionBuffer BarrierBuf;

	const float HalfRoad = TrackWidthCm * 0.5f;
	const float CurbOuter = HalfRoad + CurbWidthCm;
	const float BarrierDist = CurbOuter + RunoffWidthCm;
	const float CurbHeightCm = 3.0f;

	for (int32 i = 0; i < NumSegments; ++i)
	{
		const FTrackSampleFrame& P = Frames[i];
		const FTrackSampleFrame& C = Frames[i + 1];
		const FVector AvgNormal = ((P.Up + C.Up) * 0.5f).GetSafeNormal();
		const FVector AvgForward = ((P.Forward + C.Forward) * 0.5f).GetSafeNormal();
		const float PrevV = P.DistanceCm / 500.0f;
		const float CurV = C.DistanceCm / 500.0f;

		// Section 0: Asphalt main racing surface (calibrated sRGB charcoal for Power 2.2 PBR conversion)
		AsphaltBuf.AddQuadStrip(
			P.Location - P.Right * HalfRoad, P.Location + P.Right * HalfRoad,
			C.Location - C.Right * HalfRoad, C.Location + C.Right * HalfRoad,
			AvgNormal, AvgForward, PrevV, CurV,
			FColor(74, 78, 84), FColor(74, 78, 84));

		// Section 1: FIA white boundary stripes + alternating red/white rumble curbs
		const FColor EdgeLineColor(232, 234, 238);
		const float EdgeLineWidthCm = 14.0f;
		const FVector EdgeLift = P.Up * 0.6f;
		const FVector CEdgeLift = C.Up * 0.6f;
		CurbBuf.AddQuadStrip(
			P.Location - P.Right * HalfRoad + EdgeLift, P.Location - P.Right * (HalfRoad - EdgeLineWidthCm) + EdgeLift,
			C.Location - C.Right * HalfRoad + CEdgeLift, C.Location - C.Right * (HalfRoad - EdgeLineWidthCm) + CEdgeLift,
			AvgNormal, AvgForward, PrevV, CurV, EdgeLineColor, EdgeLineColor);
		CurbBuf.AddQuadStrip(
			P.Location + P.Right * (HalfRoad - EdgeLineWidthCm) + EdgeLift, P.Location + P.Right * HalfRoad + EdgeLift,
			C.Location + C.Right * (HalfRoad - EdgeLineWidthCm) + CEdgeLift, C.Location + C.Right * HalfRoad + CEdgeLift,
			AvgNormal, AvgForward, PrevV, CurV, EdgeLineColor, EdgeLineColor);

		// Checkered Start/Finish Strip across grid origin (segment 0) + Painted F1 Grid U-Boxes (P1..P8)
		if (i == 0)
		{
			const int32 CheckCount = 12;
			const float CellWidth = (TrackWidthCm - 2.0f * EdgeLineWidthCm) / static_cast<float>(CheckCount);
			const float StartLat = -HalfRoad + EdgeLineWidthCm;
			const FVector LineOffset = AvgForward * 150.0f;
			const FVector LineLift = AvgNormal * 0.9f;
			for (int32 Cell = 0; Cell < CheckCount; ++Cell)
			{
				const float L0 = StartLat + Cell * CellWidth;
				const float L1 = L0 + CellWidth;
				const FColor CheckColor = ((Cell % 2) == 0) ? FColor(238, 238, 240) : FColor(24, 24, 28);
				CurbBuf.AddQuadStrip(
					P.Location + P.Right * L0 + LineLift, P.Location + P.Right * L1 + LineLift,
					P.Location + P.Right * L0 + LineOffset + LineLift, P.Location + P.Right * L1 + LineOffset + LineLift,
					AvgNormal, AvgForward, 0.0f, 1.0f, CheckColor, CheckColor);
			}

			// Painted white F1 Starting Grid U-Boxes behind Start/Finish
			const FColor GridPaint(240, 242, 246);
			for (int32 Slot = 0; Slot < 8; ++Slot)
			{
				const int32 Row = Slot / 2;
				const bool bRight = (Slot % 2) == 1;
				const float StaggerExtra = bRight ? (GridRowSpacingCm * 0.45f) : 0.0f;
				const float BoxDist = WrapSplineDistance(TotalLength - PoleDistanceBehindStartCm - Row * GridRowSpacingCm - StaggerExtra, TotalLength);
				const FVector BC = TrackSpline->GetLocationAtDistanceAlongSpline(BoxDist, ESplineCoordinateSpace::Local) + AvgNormal * 1.1f;
				const FVector BF = TrackSpline->GetDirectionAtDistanceAlongSpline(BoxDist, ESplineCoordinateSpace::Local).GetSafeNormal();
				const FVector BR = FVector::CrossProduct(AvgNormal, BF).GetSafeNormal();
				const FVector Center = BC + BR * (bRight ? GridColumnOffsetCm : -GridColumnOffsetCm);
				const float FrontOff = 235.0f;
				const float SideOff = 128.0f;
				const float LineT = 16.0f;
				const float RailLen = 190.0f;
				// Front bar
				CurbBuf.AddQuadStrip(
					Center + BF * FrontOff - BR * SideOff, Center + BF * FrontOff + BR * SideOff,
					Center + BF * (FrontOff + LineT) - BR * SideOff, Center + BF * (FrontOff + LineT) + BR * SideOff,
					AvgNormal, BF, 0.0f, 1.0f, GridPaint, GridPaint);
				// Left & right side guide rails
				CurbBuf.AddQuadStrip(
					Center + BF * (FrontOff - RailLen) - BR * SideOff, Center + BF * (FrontOff - RailLen) - BR * (SideOff - LineT),
					Center + BF * FrontOff - BR * SideOff, Center + BF * FrontOff - BR * (SideOff - LineT),
					AvgNormal, BF, 0.0f, 1.0f, GridPaint, GridPaint);
				CurbBuf.AddQuadStrip(
					Center + BF * (FrontOff - RailLen) + BR * (SideOff - LineT), Center + BF * (FrontOff - RailLen) + BR * SideOff,
					Center + BF * FrontOff + BR * (SideOff - LineT), Center + BF * FrontOff + BR * SideOff,
					AvgNormal, BF, 0.0f, 1.0f, GridPaint, GridPaint);
			}
		}

		const bool bRedSegment = (i % 2) == 0;
		const FColor CurbColor = bRedSegment ? FColor(215, 24, 24) : FColor(232, 232, 236);

		if (CurbWidthCm > 0.0f)
		{
			CurbBuf.AddQuadStrip(
				P.Location - P.Right * CurbOuter + P.Up * CurbHeightCm, P.Location - P.Right * HalfRoad,
				C.Location - C.Right * CurbOuter + C.Up * CurbHeightCm, C.Location - C.Right * HalfRoad,
				AvgNormal, AvgForward, PrevV, CurV, CurbColor, CurbColor);

			CurbBuf.AddQuadStrip(
				P.Location + P.Right * HalfRoad, P.Location + P.Right * CurbOuter + P.Up * CurbHeightCm,
				C.Location + C.Right * HalfRoad, C.Location + C.Right * CurbOuter + C.Up * CurbHeightCm,
				AvgNormal, AvgForward, PrevV, CurV, CurbColor, CurbColor);
		}

		// Section 2: Runoff aprons (left and right)
		if (RunoffWidthCm > 0.0f)
		{
			const FColor RunoffColor(96, 102, 110);
			RunoffBuf.AddQuadStrip(
				P.Location - P.Right * BarrierDist, P.Location - P.Right * CurbOuter,
				C.Location - C.Right * BarrierDist, C.Location - C.Right * CurbOuter,
				AvgNormal, AvgForward, PrevV, CurV, RunoffColor, RunoffColor);

			RunoffBuf.AddQuadStrip(
				P.Location + P.Right * CurbOuter, P.Location + P.Right * BarrierDist,
				C.Location + C.Right * CurbOuter, C.Location + C.Right * BarrierDist,
				AvgNormal, AvgForward, PrevV, CurV, RunoffColor, RunoffColor);
		}

		// Section 3: Left and right perimeter safety barriers (matte TechPro / Armco slate)
		const FVector AvgLeftWallNormal = ((P.Right + C.Right) * 0.5f).GetSafeNormal();
		const FColor BarrierColor = ((i % 4) == 0) ? FColor(210, 28, 32) : FColor(74, 84, 98);

		// Left barrier faces +Right (inward toward track)
		BarrierBuf.AddQuadStrip(
			P.Location - P.Right * BarrierDist + P.Up * BarrierHeightCm, P.Location - P.Right * BarrierDist,
			C.Location - C.Right * BarrierDist + C.Up * BarrierHeightCm, C.Location - C.Right * BarrierDist,
			AvgLeftWallNormal, AvgForward, PrevV, CurV, BarrierColor, BarrierColor);

		// Right barrier faces -Right (inward toward track) — invert U/V cleanly so sponsor text is upright & left-to-right!
		{
			const int32 BaseIdx = BarrierBuf.Vertices.Num();
			const FVector PBot = P.Location + P.Right * BarrierDist;
			const FVector PTop = PBot + P.Up * BarrierHeightCm;
			const FVector CBot = C.Location + C.Right * BarrierDist;
			const FVector CTop = CBot + C.Up * BarrierHeightCm;
			BarrierBuf.Vertices.Add(PBot);
			BarrierBuf.Vertices.Add(CBot);
			BarrierBuf.Vertices.Add(CTop);
			BarrierBuf.Vertices.Add(PTop);
			for (int32 k = 0; k < 4; ++k)
			{
				BarrierBuf.Normals.Add(-AvgLeftWallNormal);
				BarrierBuf.Tangents.Add(FProcMeshTangent(AvgForward, false));
				BarrierBuf.Colors.Add(BarrierColor);
			}
			BarrierBuf.UVs.Add(FVector2D(1.0f, -PrevV));
			BarrierBuf.UVs.Add(FVector2D(1.0f, -CurV));
			BarrierBuf.UVs.Add(FVector2D(0.0f, -CurV));
			BarrierBuf.UVs.Add(FVector2D(0.0f, -PrevV));
			UKismetProceduralMeshLibrary::ConvertQuadToTriangles(BarrierBuf.Triangles, BaseIdx + 0, BaseIdx + 3, BaseIdx + 2, BaseIdx + 1);
		}

		// Solid outer concrete wall + top cap (80 cm thick) in RunoffBuf so cars cannot tunnel or vault through,
		// and sponsor billboard textures stay cleanly on the inward track-facing surface only.
		{
			const float BarrierOuterDist = BarrierDist + BarrierThicknessCm;
			const FColor ConcreteColor(66, 74, 86);

			// Left top cap (+Up)
			RunoffBuf.AddQuadStrip(
				P.Location - P.Right * BarrierOuterDist + P.Up * BarrierHeightCm,
				P.Location - P.Right * BarrierDist + P.Up * BarrierHeightCm,
				C.Location - C.Right * BarrierOuterDist + C.Up * BarrierHeightCm,
				C.Location - C.Right * BarrierDist + C.Up * BarrierHeightCm,
				AvgNormal, AvgForward, PrevV, CurV, ConcreteColor, ConcreteColor);

			// Left outer back wall (-Right)
			RunoffBuf.AddQuadStrip(
				P.Location - P.Right * BarrierOuterDist,
				P.Location - P.Right * BarrierOuterDist + P.Up * BarrierHeightCm,
				C.Location - C.Right * BarrierOuterDist,
				C.Location - C.Right * BarrierOuterDist + C.Up * BarrierHeightCm,
				-AvgLeftWallNormal, AvgForward, PrevV, CurV, ConcreteColor, ConcreteColor);

			// Right top cap (+Up)
			RunoffBuf.AddQuadStrip(
				P.Location + P.Right * BarrierDist + P.Up * BarrierHeightCm,
				P.Location + P.Right * BarrierOuterDist + P.Up * BarrierHeightCm,
				C.Location + C.Right * BarrierDist + C.Up * BarrierHeightCm,
				C.Location + C.Right * BarrierOuterDist + C.Up * BarrierHeightCm,
				AvgNormal, AvgForward, PrevV, CurV, ConcreteColor, ConcreteColor);

			// Right outer back wall (+Right)
			RunoffBuf.AddQuadStrip(
				P.Location + P.Right * BarrierOuterDist + P.Up * BarrierHeightCm,
				P.Location + P.Right * BarrierOuterDist,
				C.Location + C.Right * BarrierOuterDist + C.Up * BarrierHeightCm,
				C.Location + C.Right * BarrierOuterDist,
				AvgLeftWallNormal, AvgForward, PrevV, CurV, ConcreteColor, ConcreteColor);
		}
	}

	TrackMesh->ClearAllMeshSections();

	auto CommitSection = [this](int32 SectionIdx, const FRibbonSectionBuffer& Buf, UMaterialInterface* Material)
	{
		TrackMesh->CreateMeshSection(SectionIdx, Buf.Vertices, Buf.Triangles, Buf.Normals, Buf.UVs, Buf.Colors, Buf.Tangents, true);
		if (Material)
		{
			TrackMesh->SetMaterial(SectionIdx, Material);
		}
	};

	CommitSection(0, AsphaltBuf, AsphaltMaterial);
	CommitSection(1, CurbBuf, CurbMaterial);
	CommitSection(2, RunoffBuf, RunoffMaterial);
	CommitSection(3, BarrierBuf, BarrierMaterial);
	TrackMesh->MarkRenderStateDirty();
}

float AApexTrackSpline::GetTrackLengthCm() const
{
	return TrackSpline ? TrackSpline->GetSplineLength() : 0.0f;
}

FTransform AApexTrackSpline::GetStartingGridTransform(int32 GridSlotIndex) const
{
	if (!TrackSpline)
	{
		return GetActorTransform();
	}

	const float TotalLength = TrackSpline->GetSplineLength();
	const int32 ClampedSlot = FMath::Max(0, GridSlotIndex);
	const int32 Row = ClampedSlot / 2;
	const bool bRightSide = (ClampedSlot % 2) == 1;
	const float StaggerExtra = bRightSide ? (GridRowSpacingCm * 0.45f) : 0.0f;

	const float Distance = WrapSplineDistance(
		TotalLength - PoleDistanceBehindStartCm - (Row * GridRowSpacingCm) - StaggerExtra,
		TotalLength);

	const FVector CenterWorld = TrackSpline->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
	const FVector ForwardWorld = TrackSpline->GetDirectionAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World).GetSafeNormal();
	const FVector UpWorld = TrackSpline->GetUpVectorAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World).GetSafeNormal();
	const FVector RightWorld = FVector::CrossProduct(UpWorld, ForwardWorld).GetSafeNormal();

	const float Lateral = bRightSide ? GridColumnOffsetCm : -GridColumnOffsetCm;
	const FVector SpawnLoc = CenterWorld + RightWorld * Lateral + UpWorld * 10.0f;
	const FRotator SpawnRot = FRotationMatrix::MakeFromXZ(ForwardWorld, UpWorld).Rotator();

	return FTransform(SpawnRot, SpawnLoc, FVector::OneVector);
}

float AApexTrackSpline::GetDistanceAlongTrack(const FVector& WorldLocation) const
{
	if (!TrackSpline)
	{
		return 0.0f;
	}
	const float InputKey = TrackSpline->FindInputKeyClosestToWorldLocation(WorldLocation);
	return TrackSpline->GetDistanceAlongSplineAtSplineInputKey(InputKey);
}

void AApexTrackSpline::GetClosestTrackPointInfo(const FVector& WorldLocation, FVector& OutClosestLocation, float& OutSignedLateralOffset) const
{
	if (!TrackSpline)
	{
		OutClosestLocation = WorldLocation;
		OutSignedLateralOffset = 0.0f;
		return;
	}

	const float InputKey = TrackSpline->FindInputKeyClosestToWorldLocation(WorldLocation);
	OutClosestLocation = TrackSpline->GetLocationAtSplineInputKey(InputKey, ESplineCoordinateSpace::World);
	const FVector Forward = TrackSpline->GetDirectionAtSplineInputKey(InputKey, ESplineCoordinateSpace::World).GetSafeNormal();
	const FVector Up = TrackSpline->GetUpVectorAtSplineInputKey(InputKey, ESplineCoordinateSpace::World).GetSafeNormal();
	const FVector Right = FVector::CrossProduct(Up, Forward).GetSafeNormal();

	OutSignedLateralOffset = FVector::DotProduct(WorldLocation - OutClosestLocation, Right);
}

float AApexTrackSpline::GetSignedLateralOffset(const FVector& WorldLocation) const
{
	FVector ClosestLoc;
	float LateralOffset = 0.0f;
	GetClosestTrackPointInfo(WorldLocation, ClosestLoc, LateralOffset);
	return LateralOffset;
}

bool AApexTrackSpline::IsWithinTrackLimits(const FVector& WorldLocation, float ExtraToleranceCm) const
{
	const float MaxLegalHalfWidth = (TrackWidthCm * 0.5f) + CurbWidthCm + ExtraToleranceCm;
	return FMath::Abs(GetSignedLateralOffset(WorldLocation)) <= MaxLegalHalfWidth;
}
