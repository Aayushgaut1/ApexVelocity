#include "UI/ApexTrackMinimapWidget.h"
#include "Components/SplineComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Graphics/ApexVehicleVisualsComponent.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Track/ApexTrackSpline.h"
#include "Vehicle/ApexFormulaVehicle.h"

namespace
{
	FLinearColor GetMinimapTeamColor(int32 TeamIndex)
	{
		static const FLinearColor TeamColors[] =
		{
			FLinearColor(0.92f, 0.14f, 0.18f, 1.0f), // 0: Crimson
			FLinearColor(0.10f, 0.78f, 0.96f, 1.0f), // 1: Volt Teal
			FLinearColor(0.12f, 0.72f, 0.42f, 1.0f), // 2: Emerald
			FLinearColor(1.00f, 0.48f, 0.10f, 1.0f), // 3: Papaya Orange
			FLinearColor(0.24f, 0.48f, 1.00f, 1.0f), // 4: Royal Cobalt
			FLinearColor(0.82f, 0.85f, 0.90f, 1.0f)  // 5: Silver
		};
		return TeamColors[FMath::Abs(TeamIndex) % UE_ARRAY_COUNT(TeamColors)];
	}
}

UApexTrackMinimapWidget::UApexTrackMinimapWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UApexTrackMinimapWidget::CacheTrackSplineIfNeeded(UWorld* World)
{
	if (!World)
	{
		return;
	}

	if (CachedTrackActor.IsValid() && CachedTrackPoints.Num() >= 2)
	{
		return;
	}

	AApexTrackSpline* TrackActor = nullptr;
	for (TActorIterator<AApexTrackSpline> It(World); It; ++It)
	{
		TrackActor = *It;
		break;
	}

	if (!TrackActor || !TrackActor->GetTrackSpline())
	{
		return;
	}

	const USplineComponent* Spline = TrackActor->GetTrackSpline();
	const float TotalLen = Spline->GetSplineLength();
	if (TotalLen <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	CachedTrackActor = TrackActor;
	CachedTrackPoints.Reset();
	const int32 NumSamples = FMath::Max(24, SplineSampleCount);
	CachedTrackPoints.Reserve(NumSamples + 1);

	BoundsMin = FVector2D(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
	BoundsMax = FVector2D(-TNumericLimits<double>::Max(), -TNumericLimits<double>::Max());

	for (int32 i = 0; i <= NumSamples; ++i)
	{
		const float Dist = (i == NumSamples) ? 0.0f : (TotalLen * static_cast<float>(i) / static_cast<float>(NumSamples));
		const FVector Pt = Spline->GetLocationAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::World);
		CachedTrackPoints.Add(Pt);
		BoundsMin.X = FMath::Min(BoundsMin.X, Pt.X);
		BoundsMin.Y = FMath::Min(BoundsMin.Y, Pt.Y);
		BoundsMax.X = FMath::Max(BoundsMax.X, Pt.X);
		BoundsMax.Y = FMath::Max(BoundsMax.Y, Pt.Y);
	}

	StartFinishWorldPos = Spline->GetLocationAtDistanceAlongSpline(0.0f, ESplineCoordinateSpace::World);
	const FVector Fwd = Spline->GetDirectionAtDistanceAlongSpline(0.0f, ESplineCoordinateSpace::World).GetSafeNormal2D();
	StartFinishNormal2D = FVector2D(-Fwd.Y, Fwd.X).GetSafeNormal();
}

void UApexTrackMinimapWidget::RefreshMapData()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	CacheTrackSplineIfNeeded(World);

	LiveMarkers.Reset();
	bHasPlayerMarker = false;

	const APlayerController* PC = GetOwningPlayer();
	const APawn* PlayerPawn = PC ? PC->GetPawn() : nullptr;

	for (TActorIterator<AApexFormulaVehicle> It(World); It; ++It)
	{
		const AApexFormulaVehicle* Car = *It;
		if (!Car)
		{
			continue;
		}

		FApexMinimapMarker Marker;
		Marker.WorldLocation = Car->GetActorLocation();
		const FVector Fwd3D = Car->GetActorForwardVector();
		Marker.ForwardDir2D = FVector2D(Fwd3D.X, Fwd3D.Y).GetSafeNormal();
		if (Marker.ForwardDir2D.IsNearlyZero())
		{
			Marker.ForwardDir2D = FVector2D(1.0f, 0.0f);
		}

		Marker.bIsPlayer = (Car == PlayerPawn) || (!PlayerPawn && Car->IsPlayerControlled());
		if (Marker.bIsPlayer)
		{
			Marker.Color = FLinearColor(0.15f, 0.90f, 1.00f, 1.0f);
			bHasPlayerMarker = true;
		}
		else
		{
			const UApexVehicleVisualsComponent* Visuals = Car->GetVehicleVisualsComponent();
			const int32 TeamIdx = Visuals ? Visuals->GetTeamLiveryIndex() : 1;
			Marker.Color = GetMinimapTeamColor(TeamIdx);
		}

		LiveMarkers.Add(Marker);
	}
}

FVector2D UApexTrackMinimapWidget::ProjectWorldToMap(const FVector& WorldLocation, const FVector2D& CanvasSize) const
{
	const float TopHeaderOffset = 18.0f;
	const float UsableW = FMath::Max(16.0f, CanvasSize.X - PaddingPx * 2.0f);
	const float UsableH = FMath::Max(16.0f, CanvasSize.Y - PaddingPx * 2.0f - TopHeaderOffset);

	const double WorldW = FMath::Max(100.0, BoundsMax.X - BoundsMin.X);
	const double WorldH = FMath::Max(100.0, BoundsMax.Y - BoundsMin.Y);

	const double Scale = FMath::Min(UsableW / WorldW, UsableH / WorldH);
	const double DrawnW = WorldW * Scale;
	const double DrawnH = WorldH * Scale;

	const double OriginX = PaddingPx + (UsableW - DrawnW) * 0.5;
	const double OriginY = TopHeaderOffset + PaddingPx + (UsableH - DrawnH) * 0.5;

	// Unmirrored overhead view: world +X maps RIGHT, world +Y maps DOWN (left turn bends upward)
	const double NormX = (WorldLocation.X - BoundsMin.X) / WorldW;
	const double NormY = (WorldLocation.Y - BoundsMin.Y) / WorldH;
	return FVector2D(
		static_cast<float>(OriginX + NormX * DrawnW),
		static_cast<float>(OriginY + NormY * DrawnH));
}

int32 UApexTrackMinimapWidget::NativePaint(
	const FPaintArgs& Args,
	const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements,
	int32 LayerId,
	const FWidgetStyle& InWidgetStyle,
	bool bParentEnabled) const
{
	int32 OutLayer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

	const FVector2D Size = AllottedGeometry.GetLocalSize();
	if (Size.X < 32.0f || Size.Y < 32.0f)
	{
		return OutLayer;
	}

	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));

	// 1. Dark carbon broadcast backdrop + subtle slate outline
	FSlateDrawElement::MakeBox(
		OutDrawElements,
		OutLayer,
		AllottedGeometry.ToPaintGeometry(),
		WhiteBrush,
		ESlateDrawEffect::None,
		FLinearColor(0.03f, 0.04f, 0.06f, 0.84f));
	++OutLayer;

	const TArray<FVector2D> FramePts = {
		FVector2D(0.5f, 0.5f),
		FVector2D(Size.X - 0.5f, 0.5f),
		FVector2D(Size.X - 0.5f, Size.Y - 0.5f),
		FVector2D(0.5f, Size.Y - 0.5f),
		FVector2D(0.5f, 0.5f)
	};
	FSlateDrawElement::MakeLines(
		OutDrawElements,
		OutLayer,
		AllottedGeometry.ToPaintGeometry(),
		FramePts,
		ESlateDrawEffect::None,
		FLinearColor(0.18f, 0.65f, 0.80f, 0.55f),
		true,
		1.2f);

	// Header caption ("CIRCUIT MAP")
	const FSlateFontInfo HeaderFont = FCoreStyle::GetDefaultFontStyle("Bold", 9);
	FSlateDrawElement::MakeText(
		OutDrawElements,
		OutLayer,
		AllottedGeometry.ToPaintGeometry(FVector2D(Size.X - 16.0f, 16.0f), FSlateLayoutTransform(FVector2D(10.0f, 6.0f))),
		FText::FromString(TEXT("CIRCUIT MAP")),
		HeaderFont,
		ESlateDrawEffect::None,
		FLinearColor(0.68f, 0.78f, 0.88f, 0.92f));
	++OutLayer;

	// 2. Closed-loop track ribbon (dark outline + crisp racing surface)
	if (CachedTrackPoints.Num() >= 2)
	{
		TArray<FVector2D> ScreenPts;
		ScreenPts.Reserve(CachedTrackPoints.Num());
		for (const FVector& Pt : CachedTrackPoints)
		{
			ScreenPts.Add(ProjectWorldToMap(Pt, Size));
		}

		FSlateDrawElement::MakeLines(
			OutDrawElements,
			OutLayer,
			AllottedGeometry.ToPaintGeometry(),
			ScreenPts,
			ESlateDrawEffect::None,
			FLinearColor(0.06f, 0.08f, 0.11f, 0.96f),
			true,
			8.0f);
		++OutLayer;

		FSlateDrawElement::MakeLines(
			OutDrawElements,
			OutLayer,
			AllottedGeometry.ToPaintGeometry(),
			ScreenPts,
			ESlateDrawEffect::None,
			FLinearColor(0.64f, 0.70f, 0.78f, 0.96f),
			true,
			4.0f);
		++OutLayer;

		// 3. Start / Finish line bar perpendicular to spline tangent
		const FVector2D SFPos = ProjectWorldToMap(StartFinishWorldPos, Size);
		const FVector2D SFPerp = StartFinishNormal2D.GetSafeNormal() * 7.5f;
		const TArray<FVector2D> SFLine = { SFPos - SFPerp, SFPos + SFPerp };
		FSlateDrawElement::MakeLines(
			OutDrawElements,
			OutLayer,
			AllottedGeometry.ToPaintGeometry(),
			SFLine,
			ESlateDrawEffect::None,
			FLinearColor(1.0f, 1.0f, 1.0f, 1.0f),
			true,
			3.2f);
		++OutLayer;
	}

	// 4. AI opponent dots (drawn underneath player marker)
	const FVector2D AISize(7.0f, 7.0f);
	const FVector2D AIOutlineSize(9.5f, 9.5f);
	for (const FApexMinimapMarker& Marker : LiveMarkers)
	{
		if (Marker.bIsPlayer)
		{
			continue;
		}
		const FVector2D Pos = ProjectWorldToMap(Marker.WorldLocation, Size);
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			OutLayer,
			AllottedGeometry.ToPaintGeometry(AIOutlineSize, FSlateLayoutTransform(Pos - AIOutlineSize * 0.5f)),
			WhiteBrush,
			ESlateDrawEffect::None,
			FLinearColor(0.02f, 0.03f, 0.04f, 0.95f));
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			OutLayer + 1,
			AllottedGeometry.ToPaintGeometry(AISize, FSlateLayoutTransform(Pos - AISize * 0.5f)),
			WhiteBrush,
			ESlateDrawEffect::None,
			Marker.Color);
	}
	OutLayer += 2;

	// 5. Player marker (bright cyan/white dot + heading tick, drawn on top)
	for (const FApexMinimapMarker& Marker : LiveMarkers)
	{
		if (!Marker.bIsPlayer)
		{
			continue;
		}
		const FVector2D Pos = ProjectWorldToMap(Marker.WorldLocation, Size);
		const FVector2D Tip = Pos + Marker.ForwardDir2D.GetSafeNormal() * 11.0f;
		const TArray<FVector2D> HeadingLine = { Pos, Tip };

		FSlateDrawElement::MakeLines(
			OutDrawElements,
			OutLayer,
			AllottedGeometry.ToPaintGeometry(),
			HeadingLine,
			ESlateDrawEffect::None,
			FLinearColor(0.15f, 0.95f, 1.0f, 1.0f),
			true,
			2.6f);

		const FVector2D RingSize(12.5f, 12.5f);
		const FVector2D CoreSize(8.5f, 8.5f);
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			OutLayer + 1,
			AllottedGeometry.ToPaintGeometry(RingSize, FSlateLayoutTransform(Pos - RingSize * 0.5f)),
			WhiteBrush,
			ESlateDrawEffect::None,
			FLinearColor(0.15f, 0.92f, 1.0f, 1.0f));
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			OutLayer + 2,
			AllottedGeometry.ToPaintGeometry(CoreSize, FSlateLayoutTransform(Pos - CoreSize * 0.5f)),
			WhiteBrush,
			ESlateDrawEffect::None,
			FLinearColor::White);
	}
	return OutLayer + 3;
}
