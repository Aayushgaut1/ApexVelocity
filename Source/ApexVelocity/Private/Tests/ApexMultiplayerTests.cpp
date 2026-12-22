#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Core/ApexGameModeBase.h"
#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerController.h"
#include "Core/ApexPlayerState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Networking/ApexNetworkTypes.h"
#include "Networking/ApexSessionSubsystem.h"
#include "Tests/AutomationCommon.h"
#include "Track/ApexLapTimingComponent.h"
#include "Track/ApexTrackManager.h"
#include "Track/ApexTrackSpline.h"
#include "UI/ApexMultiplayerLobbyWidget.h"
#include "Vehicle/ApexFormulaVehicle.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FApexMultiplayerSessionsLobbyAndReplicationTest,
	"ApexVelocity.Multiplayer.SessionsLobbyAndReplication",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FApexMultiplayerSessionsLobbyAndReplicationTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	if (!WorldWrapper.CreateTestWorld(EWorldType::Game))
	{
		AddError(TEXT("Failed to create test world."));
		return false;
	}

	UWorld* TestWorld = WorldWrapper.GetTestWorld();
	TestWorld->SetGameMode(FURL(nullptr, TEXT("/Game/ApexVelocity/Maps/L_TestCircuit?Lobby=1?MaxPlayers=6?Laps=2?AI=0"), TRAVEL_Absolute));
	TestWorld->InitializeActorsForPlay(TestWorld->URL);

	AApexGameModeBase* GM = TestWorld->GetAuthGameMode<AApexGameModeBase>();
	AApexGameStateBase* GS = TestWorld->GetGameState<AApexGameStateBase>();
	TestNotNull(TEXT("Spawned AApexGameModeBase"), GM);
	TestNotNull(TEXT("Spawned AApexGameStateBase"), GS);
	if (!GM || !GS)
	{
		WorldWrapper.EndPlayInTestWorld();
		WorldWrapper.DestroyTestWorld(false);
		return false;
	}

	FString InitError;
	GM->InitGame(TEXT("L_TestCircuit"), TEXT("?Lobby=1?MaxPlayers=6?Laps=2?AI=0"), InitError);
	WorldWrapper.BeginPlayInTestWorld();

	// 1. Lobby mode holds countdown and tracks MaxPlayers / Laps
	TestTrue(TEXT("GameMode entered Lobby mode (?Lobby=1)"), GM->IsLobbyModeActive());
	TestEqual(TEXT("GameMode parsed MaxPlayers=6"), GM->GetMaxPlayers(), 6);
	TestTrue(TEXT("GameState reflects LobbyMode"), GS->IsLobbyMode());
	TestEqual(TEXT("RacePhase holds at WaitingToStart in Lobby"), GS->GetRacePhase(), EApexRacePhase::WaitingToStart);

	// 2. Spawn Track & 2 Human Players (PostLogin)
	AApexTrackSpline* TrackSpline = TestWorld->SpawnActor<AApexTrackSpline>(FVector::ZeroVector, FRotator::ZeroRotator);
	AApexTrackManager* TrackManager = TestWorld->SpawnActor<AApexTrackManager>(FVector::ZeroVector, FRotator::ZeroRotator);
	if (TrackManager && TrackSpline)
	{
		TrackManager->InitializeCircuit();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AApexPlayerController* PC1 = TestWorld->SpawnActor<AApexPlayerController>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	AApexPlayerController* PC2 = TestWorld->SpawnActor<AApexPlayerController>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	TestNotNull(TEXT("Spawned PC1"), PC1);
	TestNotNull(TEXT("Spawned PC2"), PC2);
	if (!PC1 || !PC2)
	{
		WorldWrapper.EndPlayInTestWorld();
		WorldWrapper.DestroyTestWorld(false);
		return false;
	}

	static_cast<AController*>(PC1)->InitPlayerState();
	static_cast<AController*>(PC2)->InitPlayerState();
	AApexPlayerState* PS1 = PC1->GetPlayerState<AApexPlayerState>();
	AApexPlayerState* PS2 = PC2->GetPlayerState<AApexPlayerState>();
	TestNotNull(TEXT("PC1 PlayerState initialized"), PS1);
	TestNotNull(TEXT("PC2 PlayerState initialized"), PS2);
	PS1->SetPlayerName(TEXT("Host_Driver"));
	PS2->SetPlayerName(TEXT("Client_Driver"));

	AApexFormulaVehicle* Car1 = TestWorld->SpawnActor<AApexFormulaVehicle>(FVector(0.0f, -200.0f, 30.0f), FRotator::ZeroRotator, SpawnParams);
	AApexFormulaVehicle* Car2 = TestWorld->SpawnActor<AApexFormulaVehicle>(FVector(0.0f, 200.0f, 30.0f), FRotator::ZeroRotator, SpawnParams);
	PC1->Possess(Car1);
	PC2->Possess(Car2);

	GM->RegisterHumanPlayer(PC1);
	GM->RegisterHumanPlayer(PC2);

	TestTrue(TEXT("First player assigned as Session Host"), PS1->IsSessionHost());
	TestFalse(TEXT("Second player is not Session Host"), PS2->IsSessionHost());
	TestEqual(TEXT("Lobby tracks 2 connected human players"), GS->GetConnectedHumanCount(), 2);
	TestFalse(TEXT("All players not ready yet"), GS->AreAllConnectedPlayersReady());

	PC2->ServerSetLobbyReady(true);
	PC2->ServerSelectTeamLivery(3);
	TestTrue(TEXT("Client ready flag replicated on PlayerState"), PS2->IsLobbyReady());
	TestEqual(TEXT("Client team livery index set to 3"), PS2->GetSelectedTeamIndex(), 3);
	TestEqual(TEXT("Client vehicle replicated team livery == 3"), Car2->GetReplicatedTeamLivery(), 3);
	TestTrue(TEXT("All connected players ready (Host + Ready Client)"), GS->AreAllConnectedPlayersReady());

	// 3. Verify Vehicle Replication Settings
	TestTrue(TEXT("AApexFormulaVehicle replicates"), Car1->GetIsReplicated());
	TestTrue(TEXT("AApexFormulaVehicle replicates movement"), Car1->IsReplicatingMovement());
	TestTrue(TEXT("NetUpdateFrequency >= 30 Hz"), Car1->GetNetUpdateFrequency() >= 30.0f);

	// 4. Verify UApexMultiplayerLobbyWidget builds cleanly and lists both drivers
	UApexMultiplayerLobbyWidget* LobbyWidget = CreateWidget<UApexMultiplayerLobbyWidget>(TestWorld, UApexMultiplayerLobbyWidget::StaticClass());
	TestNotNull(TEXT("Created UApexMultiplayerLobbyWidget"), LobbyWidget);
	if (LobbyWidget)
	{
		LobbyWidget->TakeWidget();
		LobbyWidget->RefreshLobbyState(GS);
		TestEqual(TEXT("Lobby widget shows 2 driver rows"), LobbyWidget->GetRosterRowCount(), 2);
		TestFalse(TEXT("Lobby status text populated"), LobbyWidget->GetStatusText().IsEmpty());
	}

	// 5. Verify Host starts race from lobby -> Countdown -> Racing
	PC1->ServerRequestStartMultiplayerRace();
	TestFalse(TEXT("Lobby mode exited after StartRaceFromLobby"), GM->IsLobbyModeActive());
	TestEqual(TEXT("RacePhase transitioned to Countdown"), GS->GetRacePhase(), EApexRacePhase::Countdown);

	GM->ForceLightsOut();
	TestEqual(TEXT("RacePhase transitioned to Racing"), GS->GetRacePhase(), EApexRacePhase::Racing);

	// 6. Verify Disconnect Handling (Host disconnects mid-race -> Client promoted to Host & finishes race without deadlock)
	Car2->GetLapTimingComponent()->ConfigureCheckpoints(4);
	for (int32 Lap = 0; Lap < 2; ++Lap)
	{
		for (int32 CP = 0; CP < 4; ++CP)
		{
			Car2->GetLapTimingComponent()->NotifyCheckpointCrossedAtTime(CP, CP == 0, 10.0 + Lap * 40.0 + CP * 8.0);
		}
	}
	Car2->GetLapTimingComponent()->NotifyCheckpointCrossedAtTime(0, true, 90.0);

	GM->HandlePlayerDisconnect(PC1);
	TestEqual(TEXT("Disconnected player marked Disconnected"), PS1->GetConnectionStatus(), EApexConnectionStatus::Disconnected);
	TestTrue(TEXT("Remaining connected client promoted to Host"), PS2->IsSessionHost());
	TestEqual(TEXT("Remaining connected human count == 1"), GS->GetConnectedHumanCount(), 1);

	GM->EvaluateRaceProgress(92.0);
	TestEqual(TEXT("Race finished cleanly without deadlock from disconnected player"), GS->GetRacePhase(), EApexRacePhase::Finished);

	// 7. Verify UApexSessionSubsystem lifecycle with OnlineSubsystemNull (if GameInstance available)
	if (UGameInstance* GI = TestWorld->GetGameInstance())
	{
		if (UApexSessionSubsystem* SessionSub = GI->GetSubsystem<UApexSessionSubsystem>())
		{
			TestFalse(TEXT("Rejects empty direct IP address"), SessionSub->JoinServerByAddress(TEXT("   ")));
			TestEqual(TEXT("Empty address transitions to Error state"), SessionSub->GetSessionState(), EApexSessionState::Error);
			AddInfo(FString::Printf(TEXT("SessionSubsystem active OSS: %s"), *SessionSub->GetActiveOnlineSubsystemName()));
		}
	}

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(false);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
