#include "Core/ApexPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Core/ApexGameModeBase.h"
#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerState.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "UI/ApexRaceHUDWidget.h"
#include "UI/ApexRaceResultsWidget.h"

AApexPlayerController::AApexPlayerController()
{
	RaceHUDWidgetClass = UApexRaceHUDWidget::StaticClass();
	RaceResultsWidgetClass = UApexRaceResultsWidget::StaticClass();
}

void AApexPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalPlayerController() && DefaultInputMappingContext)
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			InputSubsystem->AddMappingContext(DefaultInputMappingContext, 0);
		}
	}

	InitializeRaceUI();
	BindPlayerStateEvents();

	if (IsLocalPlayerController() && !IsRunningDedicatedServer())
	{
		bShowMouseCursor = false;
		SetInputMode(FInputModeGameOnly());
	}
}

void AApexPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	BindPlayerStateEvents();
}

void AApexPlayerController::InitPlayerState()
{
	Super::InitPlayerState();
	BindPlayerStateEvents();
}

void AApexPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	BindPlayerStateEvents();
}

void AApexPlayerController::InitializeRaceUI()
{
	if (!IsLocalPlayerController() || IsRunningDedicatedServer())
	{
		return;
	}

	if (const UWorld* World = GetWorld())
	{
		if (AApexGameStateBase* GS = World->GetGameState<AApexGameStateBase>())
		{
			GS->OnRacePhaseChanged.RemoveDynamic(this, &AApexPlayerController::HandleRacePhaseChanged);
			GS->OnRacePhaseChanged.AddDynamic(this, &AApexPlayerController::HandleRacePhaseChanged);
		}
	}

	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}

	if (!RaceHUDWidget && RaceHUDWidgetClass)
	{
		RaceHUDWidget = CreateWidget<UApexRaceHUDWidget>(this, RaceHUDWidgetClass);
		if (RaceHUDWidget)
		{
			RaceHUDWidget->AddToViewport(0);
		}
	}
}

void AApexPlayerController::BindPlayerStateEvents()
{
	if (AApexPlayerState* ApexPS = GetPlayerState<AApexPlayerState>())
	{
		ApexPS->OnStewardAlert.RemoveDynamic(this, &AApexPlayerController::HandleStewardAlert);
		ApexPS->OnStewardAlert.AddDynamic(this, &AApexPlayerController::HandleStewardAlert);
	}
}

void AApexPlayerController::HandleRacePhaseChanged(EApexRacePhase NewPhase)
{
	if (NewPhase == EApexRacePhase::Finished)
	{
		ShowRaceResultsUI();
	}
	else if (NewPhase == EApexRacePhase::Countdown || NewPhase == EApexRacePhase::WaitingToStart)
	{
		HideRaceResultsUI();
	}
}

void AApexPlayerController::HandleStewardAlert(const FApexPenaltyRecord& LatestPenalty, int32 TotalWarnings)
{
	if (!RaceHUDWidget)
	{
		return;
	}

	if (LatestPenalty.TimePenaltySeconds > 0.0f)
	{
		RaceHUDWidget->ShowStewardAlert(
			FString::Printf(TEXT("+%.1fs TIME PENALTY — %s (WARN %d)"),
				LatestPenalty.TimePenaltySeconds, *LatestPenalty.Reason.ToUpper(), TotalWarnings),
			true);
	}
	else
	{
		RaceHUDWidget->ShowStewardAlert(
			FString::Printf(TEXT("TRACK LIMITS — LAP INVALIDATED (WARNING %d)"), TotalWarnings),
			false);
	}
}

void AApexPlayerController::ShowRaceResultsUI()
{
	if (!IsLocalPlayerController() || IsRunningDedicatedServer() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}

	if (!RaceResultsWidget && RaceResultsWidgetClass)
	{
		RaceResultsWidget = CreateWidget<UApexRaceResultsWidget>(this, RaceResultsWidgetClass);
	}

	if (RaceResultsWidget)
	{
		const UWorld* World = GetWorld();
		RaceResultsWidget->RefreshClassification(World ? World->GetGameState<AApexGameStateBase>() : nullptr);
		if (!RaceResultsWidget->IsInViewport())
		{
			RaceResultsWidget->AddToViewport(10);
		}
		bShowMouseCursor = true;
		FInputModeGameAndUI InputMode;
		InputMode.SetWidgetToFocus(RaceResultsWidget->TakeWidget());
		SetInputMode(InputMode);
	}
}

void AApexPlayerController::HideRaceResultsUI()
{
	if (RaceResultsWidget && RaceResultsWidget->IsInViewport())
	{
		RaceResultsWidget->RemoveFromParent();
	}
	if (IsLocalPlayerController())
	{
		bShowMouseCursor = false;
		SetInputMode(FInputModeGameOnly());
	}
}

void AApexPlayerController::RequestRestartRace()
{
	HideRaceResultsUI();
	if (UWorld* World = GetWorld())
	{
		if (AApexGameModeBase* GM = World->GetAuthGameMode<AApexGameModeBase>())
		{
			GM->RestartCurrentRace();
		}
	}
}
