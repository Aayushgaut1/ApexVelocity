#include "UI/ApexRaceHUDWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerState.h"
#include "Engine/World.h"
#include "Expansion/ApexTireAndPitComponent.h"
#include "GameFramework/PlayerController.h"
#include "Racing/ApexTrackLimitsComponent.h"
#include "Styling/CoreStyle.h"
#include "Track/ApexLapTimingComponent.h"
#include "UI/ApexTrackMinimapWidget.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"

namespace
{
	UTextBlock* MakeHudText(
		UWidgetTree* Tree,
		const TCHAR* Name,
		const FString& InitialText,
		int32 FontSize,
		FLinearColor Color,
		bool bBold = false)
	{
		UTextBlock* Text = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(Name));
		Text->SetText(FText::FromString(InitialText));
		Text->SetColorAndOpacity(FSlateColor(Color));

		FSlateFontInfo FontInfo = FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", FontSize);
		Text->SetFont(FontInfo);
		return Text;
	}

	FString FormatGearLabel(int32 Gear)
	{
		if (Gear > 0)
		{
			return FString::FromInt(Gear);
		}
		if (Gear < 0)
		{
			return TEXT("R");
		}
		return TEXT("N");
	}
}

TSharedRef<SWidget> UApexRaceHUDWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildWidgetTree();
	}
	return Super::RebuildWidget();
}

void UApexRaceHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	RefreshHUDData(0.0f);
}

void UApexRaceHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshHUDData(InDeltaTime);
}

void UApexRaceHUDWidget::BuildWidgetTree()
{
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HUDRootCanvas"));
	RootCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = RootCanvas;

	const FLinearColor CarbonBg(0.03f, 0.04f, 0.06f, 0.84f);
	const FLinearColor AccentCyan(0.15f, 0.85f, 0.98f, 1.0f);
	const FLinearColor WhiteText(0.95f, 0.97f, 1.0f, 1.0f);
	const FLinearColor MutedText(0.68f, 0.74f, 0.82f, 1.0f);

	// --- 1. Top-Left Timing & Position Panel ---
	UBorder* TimingBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TimingBorder"));
	TimingBorder->SetBrushColor(CarbonBg);
	TimingBorder->SetPadding(FMargin(14.0f, 12.0f));
	if (UCanvasPanelSlot* TimingSlot = RootCanvas->AddChildToCanvas(TimingBorder))
	{
		TimingSlot->SetAnchors(FAnchors(0.0f, 0.0f));
		TimingSlot->SetAlignment(FVector2D(0.0f, 0.0f));
		TimingSlot->SetPosition(FVector2D(24.0f, 24.0f));
		TimingSlot->SetAutoSize(true);
	}

	UVerticalBox* TimingVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("TimingVBox"));
	TimingBorder->SetContent(TimingVBox);

	UHorizontalBox* HeaderRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HeaderRow"));
	TimingVBox->AddChildToVerticalBox(HeaderRow);

	PositionText = MakeHudText(WidgetTree, TEXT("PositionText"), TEXT("P1 / 1"), 26, AccentCyan, true);
	HeaderRow->AddChildToHorizontalBox(PositionText);

	USpacer* HeaderSpacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass(), TEXT("HeaderSpacer"));
	HeaderSpacer->SetSize(FVector2D(24.0f, 1.0f));
	HeaderRow->AddChildToHorizontalBox(HeaderSpacer);

	LapCounterText = MakeHudText(WidgetTree, TEXT("LapCounterText"), TEXT("LAP 0 / 3"), 22, WhiteText, true);
	HeaderRow->AddChildToHorizontalBox(LapCounterText);

	UHorizontalBox* CurrentLapRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CurrentLapRow"));
	TimingVBox->AddChildToVerticalBox(CurrentLapRow);

	CurrentLapTimeText = MakeHudText(WidgetTree, TEXT("CurrentLapTimeText"), TEXT("CUR --:--.---"), 18, WhiteText, true);
	CurrentLapRow->AddChildToHorizontalBox(CurrentLapTimeText);

	USpacer* ValidSpacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass(), TEXT("ValidSpacer"));
	ValidSpacer->SetSize(FVector2D(14.0f, 1.0f));
	CurrentLapRow->AddChildToHorizontalBox(ValidSpacer);

	LapValidityText = MakeHudText(WidgetTree, TEXT("LapValidityText"), TEXT("VALID"), 12, FLinearColor(0.20f, 0.92f, 0.40f, 1.0f), true);
	CurrentLapRow->AddChildToHorizontalBox(LapValidityText);

	BestLastLapText = MakeHudText(WidgetTree, TEXT("BestLastLapText"), TEXT("LAST --:--.---  |  BEST --:--.---"), 12, MutedText);
	TimingVBox->AddChildToVerticalBox(BestLastLapText);

	PenaltySummaryText = MakeHudText(WidgetTree, TEXT("PenaltySummaryText"), TEXT("WARN 0/3  |  PENALTY +0.0s"), 12, MutedText, true);
	TimingVBox->AddChildToVerticalBox(PenaltySummaryText);

	StandingsListText = MakeHudText(WidgetTree, TEXT("StandingsListText"), TEXT("P1  DRIVER  --"), 11, WhiteText);
	if (UVerticalBoxSlot* StandingsSlot = TimingVBox->AddChildToVerticalBox(StandingsListText))
	{
		StandingsSlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
	}

	// --- 2. Top-Center Formula Start Lights Gantry ---
	GantryPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("GantryPanel"));
	GantryPanel->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.92f));
	GantryPanel->SetPadding(FMargin(18.0f, 12.0f));
	if (UCanvasPanelSlot* GantrySlot = RootCanvas->AddChildToCanvas(GantryPanel))
	{
		GantrySlot->SetAnchors(FAnchors(0.5f, 0.0f));
		GantrySlot->SetAlignment(FVector2D(0.5f, 0.0f));
		GantrySlot->SetPosition(FVector2D(0.0f, 24.0f));
		GantrySlot->SetAutoSize(true);
	}

	UVerticalBox* GantryVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("GantryVBox"));
	GantryPanel->SetContent(GantryVBox);

	UHorizontalBox* LightsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("LightsRow"));
	GantryVBox->AddChildToVerticalBox(LightsRow);

	LightPods.Reset();
	for (int32 i = 0; i < 5; ++i)
	{
		UBorder* Pod = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), *FString::Printf(TEXT("StartLightPod_%d"), i));
		Pod->SetBrushColor(FLinearColor(0.12f, 0.12f, 0.14f, 1.0f));
		Pod->SetPadding(FMargin(22.0f, 22.0f));
		if (UHorizontalBoxSlot* PodSlot = LightsRow->AddChildToHorizontalBox(Pod))
		{
			PodSlot->SetPadding(FMargin(6.0f, 0.0f));
		}
		LightPods.Add(Pod);
	}

	GantryStatusText = MakeHudText(WidgetTree, TEXT("GantryStatusText"), TEXT("FORMATION HOLD"), 14, WhiteText, true);
	GantryStatusText->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* StatusSlot = GantryVBox->AddChildToVerticalBox(GantryStatusText))
	{
		StatusSlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
		StatusSlot->SetHorizontalAlignment(HAlign_Center);
	}

	// --- 3. Upper-Center Steward Alert Toast ---
	StewardAlertBanner = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("StewardAlertBanner"));
	StewardAlertBanner->SetBrushColor(FLinearColor(0.82f, 0.45f, 0.06f, 0.94f));
	StewardAlertBanner->SetPadding(FMargin(20.0f, 8.0f));
	StewardAlertBanner->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* AlertSlot = RootCanvas->AddChildToCanvas(StewardAlertBanner))
	{
		AlertSlot->SetAnchors(FAnchors(0.5f, 0.0f));
		AlertSlot->SetAlignment(FVector2D(0.5f, 0.0f));
		AlertSlot->SetPosition(FVector2D(0.0f, 130.0f));
		AlertSlot->SetAutoSize(true);
	}

	StewardAlertText = MakeHudText(WidgetTree, TEXT("StewardAlertText"), TEXT("TRACK LIMITS WARNING"), 14, WhiteText, true);
	StewardAlertBanner->SetContent(StewardAlertText);

	// --- 4. Bottom-Right Formula Telemetry Cluster ---
	UBorder* TelemetryBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TelemetryBorder"));
	TelemetryBorder->SetBrushColor(CarbonBg);
	TelemetryBorder->SetPadding(FMargin(16.0f, 12.0f));
	if (UCanvasPanelSlot* TeleSlot = RootCanvas->AddChildToCanvas(TelemetryBorder))
	{
		TeleSlot->SetAnchors(FAnchors(1.0f, 1.0f));
		TeleSlot->SetAlignment(FVector2D(1.0f, 1.0f));
		TeleSlot->SetPosition(FVector2D(-24.0f, -24.0f));
		TeleSlot->SetAutoSize(true);
	}

	UVerticalBox* TeleVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("TeleVBox"));
	TelemetryBorder->SetContent(TeleVBox);

	UHorizontalBox* SpeedGearRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SpeedGearRow"));
	TeleVBox->AddChildToVerticalBox(SpeedGearRow);

	GearText = MakeHudText(WidgetTree, TEXT("GearText"), TEXT("N"), 38, AccentCyan, true);
	SpeedGearRow->AddChildToHorizontalBox(GearText);

	USpacer* GearSpacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass(), TEXT("GearSpacer"));
	GearSpacer->SetSize(FVector2D(22.0f, 1.0f));
	SpeedGearRow->AddChildToHorizontalBox(GearSpacer);

	SpeedText = MakeHudText(WidgetTree, TEXT("SpeedText"), TEXT("0 KM/H"), 30, WhiteText, true);
	SpeedGearRow->AddChildToHorizontalBox(SpeedText);

	RPMText = MakeHudText(WidgetTree, TEXT("RPMText"), TEXT("4000 RPM"), 12, MutedText, true);
	TeleVBox->AddChildToVerticalBox(RPMText);

	RPMBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("RPMBar"));
	RPMBar->SetPercent(0.25f);
	RPMBar->SetFillColorAndOpacity(AccentCyan);
	if (UVerticalBoxSlot* RpmSlot = TeleVBox->AddChildToVerticalBox(RPMBar))
	{
		RpmSlot->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 6.0f));
	}

	ThrottleBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("ThrottleBar"));
	ThrottleBar->SetPercent(0.0f);
	ThrottleBar->SetFillColorAndOpacity(FLinearColor(0.15f, 0.90f, 0.35f, 1.0f));
	if (UVerticalBoxSlot* ThrSlot = TeleVBox->AddChildToVerticalBox(ThrottleBar))
	{
		ThrSlot->SetPadding(FMargin(0.0f, 2.0f));
	}

	BrakeBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("BrakeBar"));
	BrakeBar->SetPercent(0.0f);
	BrakeBar->SetFillColorAndOpacity(FLinearColor(0.95f, 0.16f, 0.16f, 1.0f));
	if (UVerticalBoxSlot* BrkSlot = TeleVBox->AddChildToVerticalBox(BrakeBar))
	{
		BrkSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 6.0f));
	}

	AssistsDRSText = MakeHudText(WidgetTree, TEXT("AssistsDRSText"), TEXT("DRS OFF  |  ABS ON  |  TC ON"), 11, MutedText, true);
	TeleVBox->AddChildToVerticalBox(AssistsDRSText);

	GForceText = MakeHudText(WidgetTree, TEXT("GForceText"), TEXT("LAT 0.0G  |  LON 0.0G"), 11, MutedText);
	TeleVBox->AddChildToVerticalBox(GForceText);

	TirePitText = MakeHudText(WidgetTree, TEXT("TirePitText"), TEXT("TIRE M 100% 82C  |  PITS 0"), 11, FLinearColor(0.95f, 0.85f, 0.25f, 1.0f), true);
	TeleVBox->AddChildToVerticalBox(TirePitText);

	// --- 5. Bottom-Left Live Circuit Minimap ---
	TrackMinimap = WidgetTree->ConstructWidget<UApexTrackMinimapWidget>(UApexTrackMinimapWidget::StaticClass(), TEXT("TrackMinimap"));
	if (UCanvasPanelSlot* MapSlot = RootCanvas->AddChildToCanvas(TrackMinimap))
	{
		MapSlot->SetAnchors(FAnchors(0.0f, 1.0f));
		MapSlot->SetAlignment(FVector2D(0.0f, 1.0f));
		MapSlot->SetPosition(FVector2D(24.0f, -48.0f));
		MapSlot->SetSize(FVector2D(220.0f, 175.0f));
	}

	// --- 6. Bottom-Left Controls Hint ---
	UTextBlock* ControlsHint = MakeHudText(
		WidgetTree,
		TEXT("ControlsHint"),
		TEXT("W/S or Arrows: Drive/Brake/Reverse  |  A/D: Steer  |  E/Q: Shift  |  C: Camera  |  F: DRS  |  B: Look Back  |  R: Reset  |  L: Lobby"),
		10,
		FLinearColor(0.84f, 0.88f, 0.94f, 0.90f));
	if (UCanvasPanelSlot* HintSlot = RootCanvas->AddChildToCanvas(ControlsHint))
	{
		HintSlot->SetAnchors(FAnchors(0.0f, 1.0f));
		HintSlot->SetAlignment(FVector2D(0.0f, 1.0f));
		HintSlot->SetPosition(FVector2D(24.0f, -20.0f));
		HintSlot->SetAutoSize(true);
	}
}

void UApexRaceHUDWidget::ShowStewardAlert(const FString& Message, bool bIsTimePenalty)
{
	StewardBannerTimer = 3.2f;
	if (StewardAlertText)
	{
		StewardAlertText->SetText(FText::FromString(Message));
	}
	if (StewardAlertBanner)
	{
		StewardAlertBanner->SetBrushColor(bIsTimePenalty
			? FLinearColor(0.78f, 0.10f, 0.10f, 0.95f)
			: FLinearColor(0.82f, 0.45f, 0.06f, 0.94f));
		StewardAlertBanner->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UApexRaceHUDWidget::RefreshHUDData(float DeltaTime)
{
	if (StewardBannerTimer > 0.0f)
	{
		StewardBannerTimer = FMath::Max(0.0f, StewardBannerTimer - DeltaTime);
		if (StewardBannerTimer <= 0.0f && StewardAlertBanner)
		{
			StewardAlertBanner->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	const UWorld* World = GetWorld();
	const AApexGameStateBase* GS = World ? World->GetGameState<AApexGameStateBase>() : nullptr;

	UpdateCountdownDisplay(GS, DeltaTime);
	UpdateTimingAndStandings(GS);
	UpdateVehicleTelemetry();
	if (TrackMinimap)
	{
		TrackMinimap->RefreshMapData();
	}
}

void UApexRaceHUDWidget::UpdateCountdownDisplay(const AApexGameStateBase* GS, float DeltaTime)
{
	if (!GantryPanel || !GantryStatusText)
	{
		return;
	}

	if (!GS)
	{
		GantryPanel->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const EApexRacePhase Phase = GS->GetRacePhase();
	if (Phase == EApexRacePhase::Racing && CachedRacePhase != EApexRacePhase::Racing)
	{
		LightsOutBannerTimer = 1.8f;
	}
	CachedRacePhase = Phase;

	if (LightsOutBannerTimer > 0.0f)
	{
		LightsOutBannerTimer = FMath::Max(0.0f, LightsOutBannerTimer - DeltaTime);
	}

	if (Phase == EApexRacePhase::Countdown || Phase == EApexRacePhase::WaitingToStart)
	{
		GantryPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
		const int32 Lit = GS->GetCountdownLightsLit();
		for (int32 i = 0; i < LightPods.Num(); ++i)
		{
			if (LightPods[i])
			{
				LightPods[i]->SetBrushColor(i < Lit
					? FLinearColor(0.96f, 0.08f, 0.08f, 1.0f)
					: FLinearColor(0.12f, 0.12f, 0.14f, 1.0f));
			}
		}
		GantryStatusText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		GantryStatusText->SetText(FText::FromString(
			Phase == EApexRacePhase::WaitingToStart ? TEXT("GRID READY") : FString::Printf(TEXT("LIGHTS %d / 5"), Lit)));
	}
	else if (Phase == EApexRacePhase::Racing && LightsOutBannerTimer > 0.0f)
	{
		GantryPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
		for (UBorder* Pod : LightPods)
		{
			if (Pod)
			{
				Pod->SetBrushColor(FLinearColor(0.10f, 0.85f, 0.30f, 1.0f));
			}
		}
		GantryStatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.20f, 0.95f, 0.42f, 1.0f)));
		GantryStatusText->SetText(FText::FromString(TEXT("LIGHTS OUT AND AWAY WE GO!")));
	}
	else
	{
		GantryPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UApexRaceHUDWidget::UpdateTimingAndStandings(const AApexGameStateBase* GS)
{
	const APlayerController* PC = GetOwningPlayer();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const AApexPlayerState* ApexPS = PC ? PC->GetPlayerState<AApexPlayerState>() : nullptr;
	const UApexLapTimingComponent* TimingComp = Pawn ? Pawn->FindComponentByClass<UApexLapTimingComponent>() : nullptr;
	const UApexTrackLimitsComponent* LimitsComp = Pawn ? Pawn->FindComponentByClass<UApexTrackLimitsComponent>() : nullptr;

	const TArray<FApexDriverStanding> EmptyStandings;
	const TArray<FApexDriverStanding>& Standings = GS ? GS->GetStandings() : EmptyStandings;
	const int32 TotalDrivers = FMath::Max(1, Standings.Num());
	const int32 Position = ApexPS ? ApexPS->GetRacePosition() : 1;
	const int32 TotalLaps = GS ? GS->GetTotalRaceLaps() : 3;

	const int32 CurrentLap = TimingComp ? TimingComp->GetCurrentLap() : (ApexPS ? ApexPS->GetCurrentLap() : 0);
	const int32 DisplayedLap = FMath::Clamp(CurrentLap, 0, TotalLaps);
	const double CurElapsed = TimingComp ? TimingComp->GetCurrentLapElapsedTime() : 0.0;
	const double LastLap = TimingComp ? TimingComp->GetLastLapTime() : (ApexPS ? ApexPS->GetLastLapTimeSeconds() : 0.0);
	const double BestLap = TimingComp ? TimingComp->GetBestLapTime() : (ApexPS ? ApexPS->GetBestLapTimeSeconds() : 0.0);
	const bool bLapValid = TimingComp ? TimingComp->IsCurrentLapValid() : (ApexPS ? ApexPS->IsCurrentLapValid() : true);

	const int32 Warnings = ApexPS ? ApexPS->GetTrackLimitWarnings() : (LimitsComp ? LimitsComp->GetWarningCount() : 0);
	const int32 MaxWarnings = LimitsComp ? LimitsComp->GetMaxFreeWarnings() : 3;
	const float PenaltySec = ApexPS ? ApexPS->GetTotalPenaltySeconds() : (LimitsComp ? LimitsComp->GetAccumulatedPenaltySeconds() : 0.0f);

	if (PositionText)
	{
		PositionText->SetText(FText::FromString(FString::Printf(TEXT("P%d / %d"), Position, TotalDrivers)));
	}
	if (LapCounterText)
	{
		LapCounterText->SetText(FText::FromString(
			CurrentLap == 0
				? FString::Printf(TEXT("GRID / %d LAPS"), TotalLaps)
				: FString::Printf(TEXT("LAP %d / %d"), DisplayedLap, TotalLaps)));
	}
	if (CurrentLapTimeText)
	{
		CurrentLapTimeText->SetText(FText::FromString(
			FString::Printf(TEXT("CUR %s"), *UApexLapTimingComponent::FormatLapTime(CurElapsed))));
	}
	if (LapValidityText)
	{
		LapValidityText->SetText(FText::FromString(bLapValid ? TEXT("VALID") : TEXT("INVALID LAP")));
		LapValidityText->SetColorAndOpacity(FSlateColor(
			bLapValid ? FLinearColor(0.20f, 0.92f, 0.40f, 1.0f) : FLinearColor(0.95f, 0.18f, 0.18f, 1.0f)));
	}
	if (BestLastLapText)
	{
		BestLastLapText->SetText(FText::FromString(FString::Printf(
			TEXT("LAST %s  |  BEST %s"),
			*UApexLapTimingComponent::FormatLapTime(LastLap),
			*UApexLapTimingComponent::FormatLapTime(BestLap))));
	}
	if (PenaltySummaryText)
	{
		PenaltySummaryText->SetText(FText::FromString(FString::Printf(
			TEXT("WARN %d/%d  |  PENALTY +%.1fs"), Warnings, MaxWarnings, PenaltySec)));
		PenaltySummaryText->SetColorAndOpacity(FSlateColor(
			PenaltySec > 0.0f ? FLinearColor(0.95f, 0.25f, 0.25f, 1.0f)
			: (Warnings > 0 ? FLinearColor(0.95f, 0.72f, 0.18f, 1.0f) : FLinearColor(0.68f, 0.74f, 0.82f, 1.0f))));
	}

	if (StandingsListText)
	{
		FString TowerLines;
		const int32 MaxLines = FMath::Min(5, Standings.Num());
		for (int32 i = 0; i < MaxLines; ++i)
		{
			const FApexDriverStanding& S = Standings[i];
			const FString GapStr = (i == 0)
				? TEXT("LEADER")
				: FString::Printf(TEXT("+%.2fs"), S.GapToLeaderSeconds);
			TowerLines += FString::Printf(TEXT("P%d  %s   %s\n"), S.Position, *S.DriverName.Left(12), *GapStr);
		}
		StandingsListText->SetText(FText::FromString(TowerLines.TrimEnd()));
	}
}

void UApexRaceHUDWidget::UpdateVehicleTelemetry()
{
	const APlayerController* PC = GetOwningPlayer();
	const AApexFormulaVehicle* Vehicle = PC ? Cast<AApexFormulaVehicle>(PC->GetPawn()) : nullptr;
	const UApexVehicleMovementComponent* Movement = Vehicle ? Vehicle->GetApexMovement() : nullptr;

	if (!Movement)
	{
		return;
	}

	const FApexVehicleTelemetry Tele = Movement->GetVehicleTelemetry();
	if (SpeedText)
	{
		SpeedText->SetText(FText::FromString(FString::Printf(TEXT("%d KM/H"), FMath::RoundToInt(Tele.SpeedKMH))));
	}
	if (GearText)
	{
		GearText->SetText(FText::FromString(FormatGearLabel(Tele.CurrentGear)));
	}
	if (RPMText)
	{
		RPMText->SetText(FText::FromString(FString::Printf(TEXT("%d RPM"), FMath::RoundToInt(Tele.EngineRPM))));
	}
	if (RPMBar)
	{
		RPMBar->SetPercent(FMath::Clamp(Tele.NormalizedRPM, 0.0f, 1.0f));
		const FLinearColor RpmColor = (Tele.NormalizedRPM >= 0.88f)
			? FLinearColor(0.95f, 0.15f, 0.25f, 1.0f)
			: (Tele.NormalizedRPM >= 0.65f
				? FLinearColor(0.18f, 0.88f, 0.42f, 1.0f)
				: FLinearColor(0.15f, 0.85f, 0.98f, 1.0f));
		RPMBar->SetFillColorAndOpacity(RpmColor);
	}
	if (ThrottleBar)
	{
		ThrottleBar->SetPercent(FMath::Clamp(Tele.Throttle, 0.0f, 1.0f));
	}
	if (BrakeBar)
	{
		BrakeBar->SetPercent(FMath::Clamp(Tele.Brake, 0.0f, 1.0f));
	}
	if (AssistsDRSText)
	{
		AssistsDRSText->SetText(FText::FromString(FString::Printf(
			TEXT("DRS %s  |  ABS %s  |  SLIP %s"),
			Tele.bDRSActive ? TEXT("OPEN") : TEXT("OFF"),
			Tele.bABSActive ? TEXT("ON") : TEXT("OFF"),
			Tele.bWheelSlipping ? TEXT("YES") : TEXT("NO"))));
	}
	if (GForceText)
	{
		GForceText->SetText(FText::FromString(FString::Printf(
			TEXT("LAT %+.1fG  |  LON %+.1fG"), Tele.LateralG, Tele.LongitudinalG)));
	}
	if (TirePitText)
	{
		if (const UApexTireAndPitComponent* TirePit = Vehicle->GetTireAndPitComponent())
		{
			const FString CompLabel = UApexTireAndPitComponent::GetCompoundShortLabel(TirePit->GetCurrentCompound());
			const FString PitTag = TirePit->IsInPitStop()
				? TEXT("IN PIT")
				: (TirePit->IsPitStopRequested() ? TEXT("PIT REQ") : FString::Printf(TEXT("PITS %d"), TirePit->GetPitStopsCompleted()));
			TirePitText->SetText(FText::FromString(FString::Printf(
				TEXT("TIRE %s %.0f%% %.0fC  |  %s"),
				*CompLabel, TirePit->GetTireHealthPct(), TirePit->GetTireTemperatureC(), *PitTag)));
		}
	}
}

FString UApexRaceHUDWidget::GetDisplayedPositionText() const
{
	return PositionText ? PositionText->GetText().ToString() : FString();
}

FString UApexRaceHUDWidget::GetDisplayedLapText() const
{
	return LapCounterText ? LapCounterText->GetText().ToString() : FString();
}

FString UApexRaceHUDWidget::GetDisplayedSpeedText() const
{
	return SpeedText ? SpeedText->GetText().ToString() : FString();
}
