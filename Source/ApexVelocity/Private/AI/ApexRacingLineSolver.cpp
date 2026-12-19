#include "AI/ApexRacingLineSolver.h"
#include "Components/SplineComponent.h"
#include "Track/ApexTrackSpline.h"

namespace
{
	constexpr float GravityMS2 = 9.81f;
	constexpr float BaseCornerGripG = 2.55f;
	constexpr float BrakingDecelG = 2.35f;
	constexpr float ForwardAccelG = 1.05f;
	constexpr float MaxStraightSpeedKMH = 330.0f;
	constexpr float MinCornerSpeedKMH = 52.0f;
	constexpr float SafetyWallMarginCm = 175.0f;
}

bool UApexRacingLineSolver::BuildFromTrackSpline(const AApexTrackSpline* TrackSpline, float InSampleStepCm)
{
	Nodes.Reset();
	TrackLengthCm = 0.0f;

	if (!TrackSpline || !TrackSpline->GetTrackSpline())
	{
		return false;
	}

	const USplineComponent* Spline = TrackSpline->GetTrackSpline();
	TrackLengthCm = Spline->GetSplineLength();
	if (TrackLengthCm < 2000.0f)
	{
		return false;
	}

	const int32 NumNodes = FMath::Max(16, FMath::RoundToInt(TrackLengthCm / FMath::Max(200.0f, InSampleStepCm)));
	StepCm = TrackLengthCm / static_cast<float>(NumNodes);
	const float StepMeters = StepCm * 0.01f;

	MaxUsableHalfWidthCm = FMath::Max(250.0f, (TrackSpline->GetTrackWidthCm() * 0.5f) - SafetyWallMarginCm);
	Nodes.SetNum(NumNodes);

	// 1. Sample centerline frames
	for (int32 i = 0; i < NumNodes; ++i)
	{
		const float Dist = static_cast<float>(i) * StepCm;
		const FVector Loc = Spline->GetLocationAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::World);
		const FVector Fwd = Spline->GetDirectionAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::World).GetSafeNormal();
		const FVector Up = Spline->GetUpVectorAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::World).GetSafeNormal();
		const FVector Right = FVector::CrossProduct(Up, Fwd).GetSafeNormal();

		Nodes[i].DistanceCm = Dist;
		Nodes[i].CenterLocation = Loc;
		Nodes[i].TrackForward = Fwd;
		Nodes[i].TrackRight = Right;
	}

	// 2. Compute centerline signed curvature & raw apex-seeking lateral offsets
	const int32 Span = FMath::Clamp(FMath::RoundToInt(1400.0f / StepCm), 1, NumNodes / 8);
	const float ArcLengthMeters = static_cast<float>(Span * 2) * StepMeters;

	TArray<float> RawOffsets;
	RawOffsets.SetNumZeroed(NumNodes);

	for (int32 i = 0; i < NumNodes; ++i)
	{
		const int32 PrevIdx = (i - Span + NumNodes) % NumNodes;
		const int32 NextIdx = (i + Span) % NumNodes;

		const FVector& FwdPrev = Nodes[PrevIdx].TrackForward;
		const FVector& FwdNext = Nodes[NextIdx].TrackForward;

		const float DotFwd = FMath::Clamp(FVector::DotProduct(FwdPrev, FwdNext), -1.0f, 1.0f);
		const float TurnAngleRad = FMath::Acos(DotFwd);
		const float TurnSign = (FVector::DotProduct(FwdNext - FwdPrev, Nodes[i].TrackRight) >= 0.0f) ? 1.0f : -1.0f;
		const float SignedCurv = (TurnAngleRad * TurnSign) / FMath::Max(0.5f, ArcLengthMeters);

		Nodes[i].CurvaturePerMeter = SignedCurv;

		// Inside apex toward +TurnSign when cornering hard; smooth straight entry/exit
		const float CurvStrength = FMath::Clamp(FMath::Abs(SignedCurv) / 0.018f, 0.0f, 1.0f);
		RawOffsets[i] = TurnSign * CurvStrength * MaxUsableHalfWidthCm;
	}

	// Multi-pass circular smoothing creates natural out-in-out sweeping racing lines
	TArray<float> SmoothedOffsets = RawOffsets;
	const int32 SmoothRadius = FMath::Max(2, Span);
	for (int32 Pass = 0; Pass < 4; ++Pass)
	{
		TArray<float> NextOffsets;
		NextOffsets.SetNumZeroed(NumNodes);
		for (int32 i = 0; i < NumNodes; ++i)
		{
			float Sum = 0.0f;
			int32 Count = 0;
			for (int32 k = -SmoothRadius; k <= SmoothRadius; ++k)
			{
				const int32 Idx = (i + k + NumNodes) % NumNodes;
				Sum += SmoothedOffsets[Idx];
				++Count;
			}
			NextOffsets[i] = FMath::Clamp(Sum / static_cast<float>(Count), -MaxUsableHalfWidthCm, MaxUsableHalfWidthCm);
		}
		SmoothedOffsets = MoveTemp(NextOffsets);
	}

	for (int32 i = 0; i < NumNodes; ++i)
	{
		Nodes[i].OptimalLateralOffsetCm = SmoothedOffsets[i];
		Nodes[i].OptimalLocation = Nodes[i].CenterLocation + Nodes[i].TrackRight * SmoothedOffsets[i];
	}

	// 3. Re-evaluate curvature along the smoothed racing line & compute steady-state grip limit speeds
	const float MaxLatAccelMS2 = BaseCornerGripG * GravityMS2;
	TArray<float> SpeedMS;
	SpeedMS.SetNum(NumNodes);

	for (int32 i = 0; i < NumNodes; ++i)
	{
		const int32 PrevIdx = (i - Span + NumNodes) % NumNodes;
		const int32 NextIdx = (i + Span) % NumNodes;

		const FVector DirIn = (Nodes[i].OptimalLocation - Nodes[PrevIdx].OptimalLocation).GetSafeNormal();
		const FVector DirOut = (Nodes[NextIdx].OptimalLocation - Nodes[i].OptimalLocation).GetSafeNormal();
		const float PathArcMeters = FMath::Max(1.0f,
			((Nodes[i].OptimalLocation - Nodes[PrevIdx].OptimalLocation).Size() +
			 (Nodes[NextIdx].OptimalLocation - Nodes[i].OptimalLocation).Size()) * 0.01f);

		const float AngleRad = FMath::Acos(FMath::Clamp(FVector::DotProduct(DirIn, DirOut), -1.0f, 1.0f));
		const float RacingLineCurv = AngleRad / PathArcMeters;
		const float AbsCurv = FMath::Max(0.0004f, FMath::Max(RacingLineCurv, FMath::Abs(Nodes[i].CurvaturePerMeter) * 0.72f));

		const float MaxCornerMS = FMath::Sqrt(MaxLatAccelMS2 / AbsCurv);
		SpeedMS[i] = FMath::Clamp(MaxCornerMS, MinCornerSpeedKMH / 3.6f, MaxStraightSpeedKMH / 3.6f);
	}

	// 4. Forward acceleration pass + backward braking solver (2 closed-loop wrap passes)
	const float ForwardAccelMS2 = ForwardAccelG * GravityMS2;
	const float BrakingDecelMS2 = BrakingDecelG * GravityMS2;

	for (int32 Loop = 0; Loop < 2; ++Loop)
	{
		// Forward acceleration limit
		for (int32 i = 0; i < NumNodes; ++i)
		{
			const int32 NextIdx = (i + 1) % NumNodes;
			const float MaxExitSpeed = FMath::Sqrt(SpeedMS[i] * SpeedMS[i] + 2.0f * ForwardAccelMS2 * StepMeters);
			SpeedMS[NextIdx] = FMath::Min(SpeedMS[NextIdx], MaxExitSpeed);
		}

		// Backward braking limit
		for (int32 i = NumNodes - 1; i >= 0; --i)
		{
			const int32 NextIdx = (i + 1) % NumNodes;
			const float MaxEntrySpeed = FMath::Sqrt(SpeedMS[NextIdx] * SpeedMS[NextIdx] + 2.0f * BrakingDecelMS2 * StepMeters);
			SpeedMS[i] = FMath::Min(SpeedMS[i], MaxEntrySpeed);
		}
	}

	for (int32 i = 0; i < NumNodes; ++i)
	{
		Nodes[i].TargetSpeedKMH = FMath::Clamp(SpeedMS[i] * 3.6f, MinCornerSpeedKMH, MaxStraightSpeedKMH);
	}

	return true;
}

float UApexRacingLineSolver::WrapDistance(float DistanceCm) const
{
	if (TrackLengthCm <= KINDA_SMALL_NUMBER)
	{
		return 0.0f;
	}
	float Wrapped = FMath::Fmod(DistanceCm, TrackLengthCm);
	if (Wrapped < 0.0f)
	{
		Wrapped += TrackLengthCm;
	}
	return Wrapped;
}

FApexRacingLineNode UApexRacingLineSolver::SampleAtDistance(float DistanceCm, float ExtraLateralOffsetCm) const
{
	FApexRacingLineNode Out;
	if (Nodes.Num() == 0 || StepCm <= KINDA_SMALL_NUMBER)
	{
		return Out;
	}

	const float Wrapped = WrapDistance(DistanceCm);
	const float ExactIdx = Wrapped / StepCm;
	const int32 Idx0 = FMath::FloorToInt(ExactIdx) % Nodes.Num();
	const int32 Idx1 = (Idx0 + 1) % Nodes.Num();
	const float Alpha = FMath::Frac(ExactIdx);

	const FApexRacingLineNode& A = Nodes[Idx0];
	const FApexRacingLineNode& B = Nodes[Idx1];

	Out.DistanceCm = Wrapped;
	Out.CenterLocation = FMath::Lerp(A.CenterLocation, B.CenterLocation, Alpha);
	Out.TrackForward = FMath::Lerp(A.TrackForward, B.TrackForward, Alpha).GetSafeNormal();
	Out.TrackRight = FMath::Lerp(A.TrackRight, B.TrackRight, Alpha).GetSafeNormal();
	Out.CurvaturePerMeter = FMath::Lerp(A.CurvaturePerMeter, B.CurvaturePerMeter, Alpha);
	Out.TargetSpeedKMH = FMath::Lerp(A.TargetSpeedKMH, B.TargetSpeedKMH, Alpha);

	const float BaseOffset = FMath::Lerp(A.OptimalLateralOffsetCm, B.OptimalLateralOffsetCm, Alpha);
	const float FinalOffset = FMath::Clamp(BaseOffset + ExtraLateralOffsetCm, -MaxUsableHalfWidthCm, MaxUsableHalfWidthCm);
	Out.OptimalLateralOffsetCm = FinalOffset;
	Out.OptimalLocation = Out.CenterLocation + Out.TrackRight * FinalOffset;
	return Out;
}

float UApexRacingLineSolver::GetMinimumUpcomingSpeedKMH(float DistanceCm, float WindowLengthCm) const
{
	if (Nodes.Num() == 0 || StepCm <= KINDA_SMALL_NUMBER)
	{
		return MaxStraightSpeedKMH;
	}

	const float ClampedWindow = FMath::Max(StepCm, WindowLengthCm);
	const int32 Steps = FMath::Clamp(FMath::CeilToInt(ClampedWindow / StepCm), 1, Nodes.Num());
	const int32 StartIdx = FMath::FloorToInt(WrapDistance(DistanceCm) / StepCm) % Nodes.Num();

	float MinSpeed = MaxStraightSpeedKMH;
	for (int32 s = 0; s <= Steps; ++s)
	{
		const int32 Idx = (StartIdx + s) % Nodes.Num();
		MinSpeed = FMath::Min(MinSpeed, Nodes[Idx].TargetSpeedKMH);
	}
	return MinSpeed;
}
