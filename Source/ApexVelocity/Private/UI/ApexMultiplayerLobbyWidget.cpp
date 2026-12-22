#include "UI/ApexMultiplayerLobbyWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerController.h"
#include "Core/ApexPlayerState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Networking/ApexSessionSubsystem.h"
#include "Styling/CoreStyle.h"

namespace
{
	const TCHAR* GetLobbyTeamName(int32 TeamIndex)
	{
		static const TCHAR* Names[] = {
			TEXT("SCUDERIA"),
			TEXT("VOLT"),
			TEXT("EMERALD"),
			TEXT("PAPAYA"),
			TEXT("COBALT"),
			TEXT("SILVER")
		};
		return Names[FMath::Abs(TeamIndex) % UE_ARRAY_COUNT(Names)];
	}

	const TCHAR* GetSessionStateLabel(EApexSessionState State)
	{
		switch (State)
		{
		case EApexSessionState::Idle:         return TEXT("IDLE");
		case EApexSessionState::Creating:     return TEXT("CREATING SESSION...");
		case EApexSessionState::InLobby:      return TEXT("IN LOBBY");
		case EApexSessionState::Searching:    return TEXT("SEARCHING LAN...");
		case EApexSessionState::Joining:      return TEXT("CONNECTING...");
		case EApexSessionState::StartingRace: return TEXT("STARTING RACE...");
		case EApexSessionState::InRace:       return TEXT("IN RACE");
		case EApexSessionState::Destroying:   return TEXT("LEAVING...");
		case EApexSessionState::Error:        return TEXT("ERROR");
		default:                              return TEXT("UNKNOWN");
		}
	}

	UTextBlock* MakeLobbyText(UWidgetTree* Tree, const TCHAR* Name, const FString& TextStr, int32 Size, FLinearColor Color, bool bBold = false)
	{
		UTextBlock* T = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(Name));
		T->SetText(FText::FromString(TextStr));
		T->SetColorAndOpacity(FSlateColor(Color));
		T->SetFont(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size));
		return T;
	}

	UButton* MakeLobbyButton(UWidgetTree* Tree, const TCHAR* Name, const FString& Label, FLinearColor BgColor)
	{
		UButton* Btn = Tree->ConstructWidget<UButton>(UButton::StaticClass(), FName(Name));
		Btn->SetBackgroundColor(BgColor);
		UTextBlock* Txt = MakeLobbyText(Tree, *FString::Printf(TEXT("%s_Label"), Name), Label, 11, FLinearColor::White, true);
		Btn->SetContent(Txt);
		return Btn;
	}
}

TSharedRef<SWidget> UApexMultiplayerLobbyWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildWidgetTree();
	}
	return Super::RebuildWidget();
}

void UApexMultiplayerLobbyWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UApexSessionSubsystem* SessionSub = GI->GetSubsystem<UApexSessionSubsystem>())
		{
			SessionSub->OnSessionStateChanged.RemoveDynamic(this, &UApexMultiplayerLobbyWidget::HandleSessionStateChanged);
			SessionSub->OnSessionStateChanged.AddDynamic(this, &UApexMultiplayerLobbyWidget::HandleSessionStateChanged);
			SessionSub->OnSessionSearchComplete.RemoveDynamic(this, &UApexMultiplayerLobbyWidget::HandleSearchComplete);
			SessionSub->OnSessionSearchComplete.AddDynamic(this, &UApexMultiplayerLobbyWidget::HandleSearchComplete);
		}
	}

	if (HostButton) { HostButton->OnClicked.RemoveDynamic(this, &UApexMultiplayerLobbyWidget::HandleHostClicked); HostButton->OnClicked.AddDynamic(this, &UApexMultiplayerLobbyWidget::HandleHostClicked); }
	if (FindButton) { FindButton->OnClicked.RemoveDynamic(this, &UApexMultiplayerLobbyWidget::HandleFindClicked); FindButton->OnClicked.AddDynamic(this, &UApexMultiplayerLobbyWidget::HandleFindClicked); }
	if (JoinIPButton) { JoinIPButton->OnClicked.RemoveDynamic(this, &UApexMultiplayerLobbyWidget::HandleJoinIPClicked); JoinIPButton->OnClicked.AddDynamic(this, &UApexMultiplayerLobbyWidget::HandleJoinIPClicked); }
	if (ReadyButton) { ReadyButton->OnClicked.RemoveDynamic(this, &UApexMultiplayerLobbyWidget::HandleReadyClicked); ReadyButton->OnClicked.AddDynamic(this, &UApexMultiplayerLobbyWidget::HandleReadyClicked); }
	if (TeamButton) { TeamButton->OnClicked.RemoveDynamic(this, &UApexMultiplayerLobbyWidget::HandleTeamClicked); TeamButton->OnClicked.AddDynamic(this, &UApexMultiplayerLobbyWidget::HandleTeamClicked); }
	if (StartRaceButton) { StartRaceButton->OnClicked.RemoveDynamic(this, &UApexMultiplayerLobbyWidget::HandleStartRaceClicked); StartRaceButton->OnClicked.AddDynamic(this, &UApexMultiplayerLobbyWidget::HandleStartRaceClicked); }
	if (CloseButton) { CloseButton->OnClicked.RemoveDynamic(this, &UApexMultiplayerLobbyWidget::HandleCloseClicked); CloseButton->OnClicked.AddDynamic(this, &UApexMultiplayerLobbyWidget::HandleCloseClicked); }

	const UWorld* World = GetWorld();
	RefreshLobbyState(World ? World->GetGameState<AApexGameStateBase>() : nullptr);
}

void UApexMultiplayerLobbyWidget::BuildWidgetTree()
{
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("LobbyRootCanvas"));
	WidgetTree->RootWidget = Root;

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("LobbyPanel"));
	Panel->SetBrushColor(FLinearColor(0.03f, 0.04f, 0.06f, 0.94f));
	Panel->SetPadding(FMargin(24.0f, 20.0f));
	if (UCanvasPanelSlot* PanelSlot = Root->AddChildToCanvas(Panel))
	{
		PanelSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		PanelSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		PanelSlot->SetSize(FVector2D(760.0f, 520.0f));
	}

	UVerticalBox* MainBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("LobbyMainBox"));
	Panel->SetContent(MainBox);

	const FLinearColor Cyan(0.15f, 0.85f, 0.98f, 1.0f);
	const FLinearColor Muted(0.68f, 0.75f, 0.84f, 1.0f);
	const FLinearColor BtnDark(0.14f, 0.18f, 0.24f, 1.0f);
	const FLinearColor BtnAccent(0.08f, 0.52f, 0.68f, 1.0f);
	const FLinearColor BtnGo(0.10f, 0.62f, 0.28f, 1.0f);

	MainBox->AddChildToVerticalBox(MakeLobbyText(WidgetTree, TEXT("LobbyTitle"), TEXT("MULTIPLAYER PADDOCK & LOBBY"), 22, Cyan, true));
	HeaderSubtitleText = MakeLobbyText(WidgetTree, TEXT("HeaderSubtitle"), TEXT("SESSION: APEX VELOCITY GRAND PRIX  |  LAPS: 3  |  MAX: 8"), 11, Muted, true);
	MainBox->AddChildToVerticalBox(HeaderSubtitleText);

	SessionStatusText = MakeLobbyText(WidgetTree, TEXT("SessionStatusText"), TEXT("STATUS: IDLE"), 12, FLinearColor::White, true);
	if (UVerticalBoxSlot* StatusSlot = MainBox->AddChildToVerticalBox(SessionStatusText))
	{
		StatusSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 10.0f));
	}

	// Action buttons row
	UHorizontalBox* ActionRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ActionRow"));
	MainBox->AddChildToVerticalBox(ActionRow);

	auto AddBtn = [&](UButton* Btn)
	{
		if (UHorizontalBoxSlot* S = ActionRow->AddChildToHorizontalBox(Btn))
		{
			S->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 8.0f));
		}
	};

	HostButton = MakeLobbyButton(WidgetTree, TEXT("HostButton"), TEXT("HOST LAN"), BtnAccent);
	FindButton = MakeLobbyButton(WidgetTree, TEXT("FindButton"), TEXT("FIND SESSIONS"), BtnDark);
	ReadyButton = MakeLobbyButton(WidgetTree, TEXT("ReadyButton"), TEXT("TOGGLE READY"), BtnDark);
	TeamButton = MakeLobbyButton(WidgetTree, TEXT("TeamButton"), TEXT("CYCLE TEAM"), BtnDark);
	StartRaceButton = MakeLobbyButton(WidgetTree, TEXT("StartRaceButton"), TEXT("START RACE"), BtnGo);
	CloseButton = MakeLobbyButton(WidgetTree, TEXT("CloseButton"), TEXT("CLOSE (L)"), FLinearColor(0.45f, 0.14f, 0.14f, 1.0f));

	AddBtn(HostButton);
	AddBtn(FindButton);
	AddBtn(ReadyButton);
	AddBtn(TeamButton);
	AddBtn(StartRaceButton);
	AddBtn(CloseButton);

	// Direct IP Join Row
	UHorizontalBox* IPRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("IPRow"));
	MainBox->AddChildToVerticalBox(IPRow);

	ServerAddressInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("ServerAddressInput"));
	ServerAddressInput->SetText(FText::FromString(TEXT("127.0.0.1:7777")));
	if (UHorizontalBoxSlot* IPSlot = IPRow->AddChildToHorizontalBox(ServerAddressInput))
	{
		IPSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		IPSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 10.0f));
	}

	JoinIPButton = MakeLobbyButton(WidgetTree, TEXT("JoinIPButton"), TEXT("JOIN IP"), BtnAccent);
	if (UHorizontalBoxSlot* JoinSlot = IPRow->AddChildToHorizontalBox(JoinIPButton))
	{
		JoinSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
	}

	// Connected Roster Table
	MainBox->AddChildToVerticalBox(MakeLobbyText(WidgetTree, TEXT("RosterHeader"), TEXT("DRIVER  |  TEAM  |  ROLE  |  STATUS"), 11, Cyan, true));
	RosterListBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RosterListBox"));
	if (UVerticalBoxSlot* RosterSlot = MainBox->AddChildToVerticalBox(RosterListBox))
	{
		RosterSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		RosterSlot->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 10.0f));
	}

	MainBox->AddChildToVerticalBox(MakeLobbyText(WidgetTree, TEXT("SearchHeader"), TEXT("DISCOVERED SESSIONS"), 11, Cyan, true));
	SearchResultsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SearchResultsBox"));
	MainBox->AddChildToVerticalBox(SearchResultsBox);
}

void UApexMultiplayerLobbyWidget::RefreshLobbyState(const AApexGameStateBase* GS)
{
	const UGameInstance* GI = GetGameInstance();
	const UApexSessionSubsystem* SessionSub = GI ? GI->GetSubsystem<UApexSessionSubsystem>() : nullptr;

	if (SessionStatusText)
	{
		const FString StateStr = SessionSub ? GetSessionStateLabel(SessionSub->GetSessionState()) : TEXT("OFFLINE");
		const FString OSSStr = SessionSub ? SessionSub->GetActiveOnlineSubsystemName() : TEXT("None");
		SessionStatusText->SetText(FText::FromString(FString::Printf(TEXT("STATUS: %s  |  OSS: %s"), *StateStr, *OSSStr)));
	}

	if (HeaderSubtitleText && GS)
	{
		HeaderSubtitleText->SetText(FText::FromString(FString::Printf(
			TEXT("SESSION: %s  |  LAPS: %d  |  DRIVERS: %d / %d"),
			*GS->GetSessionDisplayName().ToUpper(),
			GS->GetTotalRaceLaps(),
			GS->GetConnectedHumanCount(),
			GS->GetMaxSessionPlayers())));
	}

	if (RosterListBox && WidgetTree)
	{
		RosterListBox->ClearChildren();
		CachedRosterRowCount = 0;

		if (GS)
		{
			const TArray<FApexLobbyPlayerEntry>& Players = GS->GetLobbyPlayers();
			for (int32 i = 0; i < Players.Num(); ++i)
			{
				const FApexLobbyPlayerEntry& Entry = Players[i];
				const TCHAR* RoleStr = Entry.bIsHost ? TEXT("HOST") : TEXT("CLIENT");
				const TCHAR* ConnStr = (Entry.ConnectionStatus == EApexConnectionStatus::Disconnected)
					? TEXT("DISCONNECTED")
					: (Entry.bIsReady ? TEXT("READY") : TEXT("WAITING"));
				const FLinearColor RowColor = (Entry.ConnectionStatus == EApexConnectionStatus::Disconnected)
					? FLinearColor(0.90f, 0.30f, 0.30f, 1.0f)
					: (Entry.bIsReady ? FLinearColor(0.22f, 0.92f, 0.45f, 1.0f) : FLinearColor::White);

				const FString RowLine = FString::Printf(
					TEXT("%s   |   %s   |   %s   |   %s"),
					*Entry.PlayerName.Left(18),
					GetLobbyTeamName(Entry.SelectedTeamIndex),
					RoleStr,
					ConnStr);
				RosterListBox->AddChildToVerticalBox(
					MakeLobbyText(WidgetTree, *FString::Printf(TEXT("RosterRow_%d"), i), RowLine, 12, RowColor));
				++CachedRosterRowCount;
			}
		}
	}
}

FString UApexMultiplayerLobbyWidget::GetStatusText() const
{
	return SessionStatusText ? SessionStatusText->GetText().ToString() : FString();
}

void UApexMultiplayerLobbyWidget::HandleHostClicked()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UApexSessionSubsystem* SessionSub = GI->GetSubsystem<UApexSessionSubsystem>())
		{
			SessionSub->HostRaceSession(TEXT("Apex Velocity Grand Prix"), TEXT("/Game/ApexVelocity/Maps/L_TestCircuit"), 8, 3, 4, true, true);
		}
	}
}

void UApexMultiplayerLobbyWidget::HandleFindClicked()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UApexSessionSubsystem* SessionSub = GI->GetSubsystem<UApexSessionSubsystem>())
		{
			SessionSub->FindRaceSessions(true, 20);
		}
	}
}

void UApexMultiplayerLobbyWidget::HandleJoinIPClicked()
{
	if (ServerAddressInput)
	{
		if (UGameInstance* GI = GetGameInstance())
		{
			if (UApexSessionSubsystem* SessionSub = GI->GetSubsystem<UApexSessionSubsystem>())
			{
				SessionSub->JoinServerByAddress(ServerAddressInput->GetText().ToString());
			}
		}
	}
}

void UApexMultiplayerLobbyWidget::HandleReadyClicked()
{
	bLocalReady = !bLocalReady;
	if (AApexPlayerController* ApexPC = Cast<AApexPlayerController>(GetOwningPlayer()))
	{
		ApexPC->ServerSetLobbyReady(bLocalReady);
	}
}

void UApexMultiplayerLobbyWidget::HandleTeamClicked()
{
	LocalTeamIndex = (LocalTeamIndex + 1) % 6;
	if (AApexPlayerController* ApexPC = Cast<AApexPlayerController>(GetOwningPlayer()))
	{
		ApexPC->ServerSelectTeamLivery(LocalTeamIndex);
	}
}

void UApexMultiplayerLobbyWidget::HandleStartRaceClicked()
{
	if (AApexPlayerController* ApexPC = Cast<AApexPlayerController>(GetOwningPlayer()))
	{
		ApexPC->ServerRequestStartMultiplayerRace();
		ApexPC->HideMultiplayerLobby();
	}
}

void UApexMultiplayerLobbyWidget::HandleCloseClicked()
{
	if (AApexPlayerController* ApexPC = Cast<AApexPlayerController>(GetOwningPlayer()))
	{
		ApexPC->HideMultiplayerLobby();
	}
}

void UApexMultiplayerLobbyWidget::HandleSessionStateChanged(EApexSessionState NewState)
{
	const UWorld* World = GetWorld();
	RefreshLobbyState(World ? World->GetGameState<AApexGameStateBase>() : nullptr);
}

void UApexMultiplayerLobbyWidget::HandleSearchComplete(const TArray<FApexSessionSearchEntry>& Results)
{
	if (!SearchResultsBox || !WidgetTree)
	{
		return;
	}
	SearchResultsBox->ClearChildren();
	if (Results.Num() == 0)
	{
		SearchResultsBox->AddChildToVerticalBox(
			MakeLobbyText(WidgetTree, TEXT("NoSessionsFound"), TEXT("No active LAN sessions found."), 11, FLinearColor(0.68f, 0.74f, 0.82f, 1.0f)));
		return;
	}
	for (int32 i = 0; i < Results.Num(); ++i)
	{
		const FApexSessionSearchEntry& Entry = Results[i];
		const FString Line = FString::Printf(TEXT("%s (%d/%d)  -  %d ms  [%d Laps]"),
			*Entry.SessionName, Entry.CurrentPlayers, Entry.MaxPlayers, Entry.PingMs, Entry.TotalLaps);
		SearchResultsBox->AddChildToVerticalBox(
			MakeLobbyText(WidgetTree, *FString::Printf(TEXT("SearchEntry_%d"), i), Line, 11, FLinearColor::White));
	}
}
