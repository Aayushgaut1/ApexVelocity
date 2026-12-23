#include "Core/ApexPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Core/ApexGameModeBase.h"
#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerState.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "UI/ApexMultiplayerLobbyWidget.h"
#include "UI/ApexRaceHUDWidget.h"
#include "UI/ApexRaceResultsWidget.h"
#include "Vehicle/ApexFormulaVehicle.h"

AApexPlayerController::AApexPlayerController()
{
	RaceHUDWidgetClass = UApexRaceHUDWidget::StaticClass();
	RaceResultsWidgetClass = UApexRaceResultsWidget::StaticClass();
	LobbyWidgetClass = UApexMultiplayerLobbyWidget::StaticClass();
}

void AApexPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::L, IE_Pressed, this, &AApexPlayerController::ToggleMultiplayerLobby);
	}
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
	if (IsLocalPlayerController() && !IsRunningDedicatedServer())
	{
		const bool bUIOpen = (LobbyWidget && LobbyWidget->IsInViewport()) || (RaceResultsWidget && RaceResultsWidget->IsInViewport());
		if (!bUIOpen)
		{
			bShowMouseCursor = false;
			SetInputMode(FInputModeGameOnly());
		}
	}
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
			GS->OnLobbyPlayersUpdated.RemoveDynamic(this, &AApexPlayerController::HandleLobbyPlayersUpdated);
			GS->OnLobbyPlayersUpdated.AddDynamic(this, &AApexPlayerController::HandleLobbyPlayersUpdated);
			if (GS->IsLobbyMode())
			{
				ShowMultiplayerLobby();
			}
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
	if (HasAuthority())
	{
		if (UWorld* World = GetWorld())
		{
			if (AApexGameModeBase* GM = World->GetAuthGameMode<AApexGameModeBase>())
			{
				GM->RestartCurrentRace();
			}
		}
	}
	else
	{
		ServerRequestRestartRace();
	}
}

void AApexPlayerController::ToggleMultiplayerLobby()
{
	if (LobbyWidget && LobbyWidget->IsInViewport())
	{
		HideMultiplayerLobby();
	}
	else
	{
		ShowMultiplayerLobby();
	}
}

void AApexPlayerController::ShowMultiplayerLobby()
{
	if (!IsLocalPlayerController() || IsRunningDedicatedServer() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
	if (!LobbyWidget && LobbyWidgetClass)
	{
		LobbyWidget = CreateWidget<UApexMultiplayerLobbyWidget>(this, LobbyWidgetClass);
	}
	if (LobbyWidget)
	{
		const UWorld* World = GetWorld();
		LobbyWidget->RefreshLobbyState(World ? World->GetGameState<AApexGameStateBase>() : nullptr);
		if (!LobbyWidget->IsInViewport())
		{
			LobbyWidget->AddToViewport(15);
		}
		bShowMouseCursor = true;
		FInputModeGameAndUI InputMode;
		InputMode.SetWidgetToFocus(LobbyWidget->TakeWidget());
		SetInputMode(InputMode);
	}
}

void AApexPlayerController::HideMultiplayerLobby()
{
	if (LobbyWidget && LobbyWidget->IsInViewport())
	{
		LobbyWidget->RemoveFromParent();
	}
	if (IsLocalPlayerController())
	{
		bShowMouseCursor = false;
		SetInputMode(FInputModeGameOnly());
	}
}

void AApexPlayerController::HandleLobbyPlayersUpdated()
{
	if (LobbyWidget && LobbyWidget->IsInViewport())
	{
		const UWorld* World = GetWorld();
		LobbyWidget->RefreshLobbyState(World ? World->GetGameState<AApexGameStateBase>() : nullptr);
	}
}

void AApexPlayerController::ServerSetLobbyReady_Implementation(bool bReady)
{
	if (AApexPlayerState* ApexPS = GetPlayerState<AApexPlayerState>())
	{
		ApexPS->SetLobbyReady(bReady);
	}
	if (UWorld* World = GetWorld())
	{
		if (AApexGameModeBase* GM = World->GetAuthGameMode<AApexGameModeBase>())
		{
			GM->RefreshLobbyRoster();
		}
	}
}

void AApexPlayerController::ServerSelectTeamLivery_Implementation(int32 TeamIndex)
{
	if (AApexPlayerState* ApexPS = GetPlayerState<AApexPlayerState>())
	{
		ApexPS->SetSelectedTeamIndex(TeamIndex);
		if (AApexFormulaVehicle* Car = Cast<AApexFormulaVehicle>(GetPawn()))
		{
			Car->SetReplicatedTeamLivery(ApexPS->GetSelectedTeamIndex());
		}
	}
	if (UWorld* World = GetWorld())
	{
		if (AApexGameModeBase* GM = World->GetAuthGameMode<AApexGameModeBase>())
		{
			GM->RefreshLobbyRoster();
		}
	}
}

void AApexPlayerController::ServerRequestStartMultiplayerRace_Implementation()
{
	if (const AApexPlayerState* ApexPS = GetPlayerState<AApexPlayerState>())
	{
		if (!ApexPS->IsSessionHost())
		{
			return;
		}
	}
	if (UWorld* World = GetWorld())
	{
		if (AApexGameModeBase* GM = World->GetAuthGameMode<AApexGameModeBase>())
		{
			GM->StartRaceFromLobby();
		}
	}
}

void AApexPlayerController::ServerRequestRestartRace_Implementation()
{
	if (UWorld* World = GetWorld())
	{
		if (AApexGameModeBase* GM = World->GetAuthGameMode<AApexGameModeBase>())
		{
			GM->RestartCurrentRace();
		}
	}
}
