#include "UI/ApexRaceResultsWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerController.h"
#include "Engine/World.h"
#include "Racing/ApexRaceTypes.h"
#include "Styling/CoreStyle.h"
#include "Track/ApexLapTimingComponent.h"

namespace
{
	UTextBlock* MakeResultsText(
		UWidgetTree* Tree,
		const FName Name,
		const FString& Text,
		int32 FontSize,
		FLinearColor Color,
		bool bBold = false)
	{
		UTextBlock* Label = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		Label->SetText(FText::FromString(Text));
		Label->SetColorAndOpacity(FSlateColor(Color));
		Label->SetFont(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", FontSize));
		return Label;
	}
}

TSharedRef<SWidget> UApexRaceResultsWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildWidgetTree();
	}
	return Super::RebuildWidget();
}

void UApexRaceResultsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (RestartButton)
	{
		RestartButton->OnClicked.RemoveDynamic(this, &UApexRaceResultsWidget::HandleRestartRaceClicked);
		RestartButton->OnClicked.AddDynamic(this, &UApexRaceResultsWidget::HandleRestartRaceClicked);
	}
	if (CloseButton)
	{
		CloseButton->OnClicked.RemoveDynamic(this, &UApexRaceResultsWidget::HandleCloseOverlayClicked);
		CloseButton->OnClicked.AddDynamic(this, &UApexRaceResultsWidget::HandleCloseOverlayClicked);
	}

	if (const UWorld* World = GetWorld())
	{
		RefreshClassification(World->GetGameState<AApexGameStateBase>());
	}
}

void UApexRaceResultsWidget::BuildWidgetTree()
{
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ResultsRootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ResultsBackdrop"));
	Backdrop->SetBrushColor(FLinearColor(0.01f, 0.02f, 0.04f, 0.84f));
	if (UCanvasPanelSlot* BackdropSlot = RootCanvas->AddChildToCanvas(Backdrop))
	{
		BackdropSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		BackdropSlot->SetOffsets(FMargin(0.0f));
	}

	UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ResultsCard"));
	Card->SetBrushColor(FLinearColor(0.05f, 0.07f, 0.10f, 0.96f));
	Card->SetPadding(FMargin(28.0f, 24.0f));
	if (UCanvasPanelSlot* CardSlot = RootCanvas->AddChildToCanvas(Card))
	{
		CardSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		CardSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		CardSlot->SetPosition(FVector2D(0.0f, 0.0f));
		CardSlot->SetAutoSize(true);
	}

	UVerticalBox* CardVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CardVBox"));
	Card->SetContent(CardVBox);

	UTextBlock* TitleText = MakeResultsText(
		WidgetTree,
		TEXT("TitleText"),
		TEXT("OFFICIAL RACE CLASSIFICATION"),
		24,
		FLinearColor(0.15f, 0.85f, 0.98f, 1.0f),
		true);
	CardVBox->AddChildToVerticalBox(TitleText);

	SubtitleText = MakeResultsText(
		WidgetTree,
		TEXT("SubtitleText"),
		TEXT("DISTANCE: 3 LAPS"),
		13,
		FLinearColor(0.75f, 0.80f, 0.86f, 1.0f),
		true);
	if (UVerticalBoxSlot* SubSlot = CardVBox->AddChildToVerticalBox(SubtitleText))
	{
		SubSlot->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 14.0f));
	}

	UTextBlock* HeaderRowText = MakeResultsText(
		WidgetTree,
		TEXT("HeaderRowText"),
		TEXT("POS  |  DRIVER            |  LAPS  |  BEST LAP   |  PENALTY  |  TOTAL TIME  |  GAP"),
		12,
		FLinearColor(0.65f, 0.72f, 0.80f, 1.0f),
		true);
	if (UVerticalBoxSlot* HeadSlot = CardVBox->AddChildToVerticalBox(HeaderRowText))
	{
		HeadSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	}

	ResultsRowsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ResultsRowsBox"));
	CardVBox->AddChildToVerticalBox(ResultsRowsBox);

	UHorizontalBox* ButtonsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ButtonsRow"));
	if (UVerticalBoxSlot* BtnRowSlot = CardVBox->AddChildToVerticalBox(ButtonsRow))
	{
		BtnRowSlot->SetPadding(FMargin(0.0f, 20.0f, 0.0f, 0.0f));
		BtnRowSlot->SetHorizontalAlignment(HAlign_Right);
	}

	RestartButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("RestartButton"));
	RestartButton->SetBackgroundColor(FLinearColor(0.12f, 0.65f, 0.85f, 1.0f));
	UTextBlock* RestartLabel = MakeResultsText(WidgetTree, TEXT("RestartLabel"), TEXT("  RESTART RACE  "), 14, FLinearColor::White, true);
	RestartButton->SetContent(RestartLabel);
	ButtonsRow->AddChildToHorizontalBox(RestartButton);

	USpacer* BtnSpacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass(), TEXT("BtnSpacer"));
	BtnSpacer->SetSize(FVector2D(14.0f, 1.0f));
	ButtonsRow->AddChildToHorizontalBox(BtnSpacer);

	CloseButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("CloseButton"));
	CloseButton->SetBackgroundColor(FLinearColor(0.22f, 0.26f, 0.32f, 1.0f));
	UTextBlock* CloseLabel = MakeResultsText(WidgetTree, TEXT("CloseLabel"), TEXT("  HIDE OVERLAY  "), 14, FLinearColor::White, true);
	CloseButton->SetContent(CloseLabel);
	ButtonsRow->AddChildToHorizontalBox(CloseButton);
}

void UApexRaceResultsWidget::RefreshClassification(const AApexGameStateBase* GameState)
{
	if (!WidgetTree || !ResultsRowsBox)
	{
		return;
	}

	ResultsRowsBox->ClearChildren();

	if (!GameState)
	{
		return;
	}

	if (SubtitleText)
	{
		SubtitleText->SetText(FText::FromString(FString::Printf(
			TEXT("RACE DISTANCE: %d LAPS  |  TOTAL DRIVERS: %d"),
			GameState->GetTotalRaceLaps(),
			GameState->GetStandings().Num())));
	}

	const TArray<FApexDriverStanding>& Standings = GameState->GetStandings();
	for (int32 i = 0; i < Standings.Num(); ++i)
	{
		const FApexDriverStanding& S = Standings[i];
		const FString BestStr = UApexLapTimingComponent::FormatLapTime(S.BestLapTimeSeconds);
		const FString TotalStr = UApexLapTimingComponent::FormatLapTime(S.EffectiveRaceTimeSeconds);
		const FString GapStr = (i == 0) ? TEXT("WINNER") : FString::Printf(TEXT("+%.3fs"), S.GapToLeaderSeconds);
		const FString DriverPad = S.DriverName.Left(16).RightPad(16);

		const FString Line = FString::Printf(
			TEXT("P%-2d  |  %s  |  %2d    |  %s  |  +%4.1fs   |  %s   |  %s"),
			S.Position,
			*DriverPad,
			S.CompletedLaps,
			*BestStr,
			S.PenaltySeconds,
			*TotalStr,
			*GapStr);

		const FLinearColor RowColor = (i == 0)
			? FLinearColor(0.98f, 0.84f, 0.25f, 1.0f)
			: FLinearColor(0.92f, 0.95f, 0.98f, 1.0f);

		UTextBlock* RowLabel = MakeResultsText(
			WidgetTree,
			*FString::Printf(TEXT("ResultRow_%d"), i),
			Line,
			13,
			RowColor,
			i == 0);

		if (UVerticalBoxSlot* RowSlot = ResultsRowsBox->AddChildToVerticalBox(RowLabel))
		{
			RowSlot->SetPadding(FMargin(0.0f, 3.0f));
		}
	}
}

int32 UApexRaceResultsWidget::GetClassificationRowCount() const
{
	return ResultsRowsBox ? ResultsRowsBox->GetChildrenCount() : 0;
}

FString UApexRaceResultsWidget::GetHeaderSubtitleText() const
{
	return SubtitleText ? SubtitleText->GetText().ToString() : FString();
}

void UApexRaceResultsWidget::HandleRestartRaceClicked()
{
	if (AApexPlayerController* PC = Cast<AApexPlayerController>(GetOwningPlayer()))
	{
		PC->RequestRestartRace();
	}
}

void UApexRaceResultsWidget::HandleCloseOverlayClicked()
{
	if (AApexPlayerController* PC = Cast<AApexPlayerController>(GetOwningPlayer()))
	{
		PC->HideRaceResultsUI();
	}
}
