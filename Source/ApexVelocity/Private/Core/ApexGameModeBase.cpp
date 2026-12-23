#include "Core/ApexGameModeBase.h"
#include "AI/ApexAIController.h"
#include "ApexVelocity.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerController.h"
#include "Core/ApexPlayerState.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Graphics/ApexGraphicsProfileLibrary.h"
#include "Graphics/ApexVehicleVisualsComponent.h"
#include "Graphics/ApexWeatherManager.h"
#include "Expansion/ApexCircuitCatalog.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"
#include "Racing/ApexTrackLimitsComponent.h"
#include "Track/ApexLapTimingComponent.h"
#include "Track/ApexTrackManager.h"
#include "Track/ApexTrackSpline.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"

namespace
{
	const TCHAR* GetAIDriverDisplayName(int32 Index)
	{
		static const TCHAR* Names[] =
		{
			TEXT("FER_16_Leclerc"),
			TEXT("RBR_01_Verstappen"),
			TEXT("MCL_04_Norris"),
			TEXT("AMR_14_Alonso"),
			TEXT("ALP_10_Gasly"),
			TEXT("WIL_23_Albon"),
			TEXT("RB_22_Tsunoda"),
			TEXT("SAU_77_Bottas"),
			TEXT("HAA_20_Hulk"),
			TEXT("MER_63_Russell"),
			TEXT("FER_55_Sainz"),
			TEXT("RBR_11_Perez"),
			TEXT("MCL_81_Piastri"),
			TEXT("AMR_18_Stroll"),
			TEXT("ALP_31_Ocon"),
			TEXT("WIL_43_Colapinto"),
			TEXT("RB_30_Lawson"),
			TEXT("SAU_24_Zhou"),
			TEXT("HAA_50_Bearman")
		};
		return Names[Index % UE_ARRAY_COUNT(Names)];
	}
}

AApexGameModeBase::AApexGameModeBase()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	GameStateClass = AApexGameStateBase::StaticClass();
	PlayerControllerClass = AApexPlayerController::StaticClass();
	PlayerStateClass = AApexPlayerState::StaticClass();
	DefaultPawnClass = AApexFormulaVehicle::StaticClass();
	AIControllerClass = AApexAIController::StaticClass();
}

void AApexGameModeBase::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	NextGridSlotIndex = 0;
	NextLobbyTeamIndex = 0;
	bAISpawnedForSession = false;
	NonPlayerFinishRecords.Reset();
	RegisteredHumanPlayers.Reset();

	const int32 OptionLaps = UGameplayStatics::GetIntOption(Options, TEXT("Laps"), TotalRaceLaps);
	TotalRaceLaps = FMath::Max(1, OptionLaps);

	const int32 OptionAI = UGameplayStatics::GetIntOption(Options, TEXT("AI"), AIOpponentCount);
	AIOpponentCount = FMath::Clamp(OptionAI, 0, 19);

	const int32 OptionLobby = UGameplayStatics::GetIntOption(Options, TEXT("Lobby"), bStartInLobbyMode ? 1 : 0);
	bStartInLobbyMode = (OptionLobby != 0);

	const int32 OptionMaxPlayers = UGameplayStatics::GetIntOption(Options, TEXT("MaxPlayers"), MaxPlayers);
	MaxPlayers = FMath::Clamp(OptionMaxPlayers, 2, 20);

	const FString OptionSessionName = UGameplayStatics::ParseOption(Options, TEXT("SessionName"));
	if (!OptionSessionName.IsEmpty())
	{
		SessionDisplayName = OptionSessionName.Replace(TEXT("_"), TEXT(" "));
	}

	const FString CircuitStr = UGameplayStatics::ParseOption(Options, TEXT("Circuit"));
	if (!CircuitStr.IsEmpty() && UApexCircuitCatalog::ParseCircuitId(CircuitStr, SelectedCircuitId))
	{
		bOverrideCircuitLayout = true;
	}
	bDynamicWeatherCycle = (UGameplayStatics::GetIntOption(Options, TEXT("DynamicWeather"), bDynamicWeatherCycle ? 1 : 0) != 0);

	const FString WeatherStr = UGameplayStatics::ParseOption(Options, TEXT("Weather"));
	if (WeatherStr.Equals(TEXT("Overcast"), ESearchCase::IgnoreCase))
	{
		InitialWeatherCondition = EApexWeatherCondition::Overcast;
	}
	else if (WeatherStr.Equals(TEXT("LightRain"), ESearchCase::IgnoreCase) || WeatherStr.Equals(TEXT("Rain"), ESearchCase::IgnoreCase))
	{
		InitialWeatherCondition = EApexWeatherCondition::LightRain;
	}
	else if (WeatherStr.Equals(TEXT("HeavyRain"), ESearchCase::IgnoreCase))
	{
		InitialWeatherCondition = EApexWeatherCondition::HeavyRain;
	}
	else if (WeatherStr.Equals(TEXT("Clear"), ESearchCase::IgnoreCase))
	{
		InitialWeatherCondition = EApexWeatherCondition::Clear;
	}
}

void AApexGameModeBase::StartPlay()
{
	if (!IsRunningDedicatedServer() && GetNetMode() != NM_DedicatedServer)
	{
		UApexGraphicsProfileLibrary::ApplyGraphicsQualityPreset(this, EApexGraphicsQualityPreset::High);
	}
	bVerificationScreenshotTaken = false;
	PendingVerificationScreenshotPath.Reset();
	FParse::Value(FCommandLine::Get(), TEXT("CaptureShot="), PendingVerificationScreenshotPath);
	Super::StartPlay();

	if (AApexTrackManager* TrackManager = FindOrInitializeTrackManager())
	{
		if (bOverrideCircuitLayout && TrackManager->GetTrackSpline())
		{
			TrackManager->GetTrackSpline()->LoadCircuitLayout(SelectedCircuitId);

			// Re-seat any human player already spawned by Super::StartPlay() onto the new circuit grid
			if (UWorld* World = GetWorld())
			{
				int32 ReseatSlot = 0;
				for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
				{
					if (APlayerController* PC = It->Get())
					{
						if (APawn* ExistingPawn = PC->GetPawn())
						{
							const FTransform GridXf = TrackManager->GetTrackSpline()->GetStartingGridTransform(ReseatSlot++);
							ExistingPawn->SetActorTransform(GridXf, false, nullptr, ETeleportType::TeleportPhysics);
							if (UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(ExistingPawn->GetRootComponent()))
							{
								RootPrim->SetPhysicsLinearVelocity(FVector::ZeroVector);
								RootPrim->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
							}
						}
					}
				}
				NextGridSlotIndex = FMath::Max(NextGridSlotIndex, ReseatSlot);
			}
		}
		if (!bStartInLobbyMode && AIOpponentCount > 0)
		{
			SpawnAIOpponents();
		}
		TrackManager->InitializeCircuit();

		if (UWorld* World = GetWorld())
		{
			AApexWeatherManager* WeatherMgr = nullptr;
			for (TActorIterator<AApexWeatherManager> It(World); It; ++It)
			{
				WeatherMgr = *It;
				break;
			}
			if (!WeatherMgr)
			{
				WeatherMgr = World->SpawnActor<AApexWeatherManager>(FVector::ZeroVector, FRotator::ZeroRotator);
			}
			if (WeatherMgr)
			{
				WeatherMgr->SetWeatherCondition(InitialWeatherCondition, 0.0f);
				WeatherMgr->EnableDynamicWeatherCycle(bDynamicWeatherCycle, 45.0f);
			}
		}
	}

	if (AApexGameStateBase* GS = GetGameState<AApexGameStateBase>())
	{
		GS->SetTotalRaceLaps(TotalRaceLaps);
		GS->SetLobbyMode(bStartInLobbyMode, SessionDisplayName, MaxPlayers);
	}

	RefreshLobbyRoster();
	SpawnGantryStartLights();

	if (bStartInLobbyMode)
	{
		if (AApexGameStateBase* GS = GetGameState<AApexGameStateBase>())
		{
			GS->SetRacePhase(EApexRacePhase::WaitingToStart);
		}
		SyncVehicleLaunchLocks(true);
	}
	else if (bAutoStartCountdown)
	{
		StartRaceCountdown();
	}
	else
	{
		ForceLightsOut();
	}

	UE_LOG(LogApexVelocity, Log, TEXT("ApexGameModeBase::StartPlay initialized (TotalRaceLaps=%d, AIOpponents=%d, Lobby=%d, Dedicated=%d)."),
		TotalRaceLaps, AIOpponentCount, bStartInLobbyMode ? 1 : 0, IsRunningDedicatedServer() ? 1 : 0);
}

void AApexGameModeBase::SpawnGantryStartLights()
{
	if (IsRunningDedicatedServer() || GetNetMode() == NM_DedicatedServer || GantryLightMIDs.Num() >= 5)
	{
		return;
	}
	UWorld* World = GetWorld();
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* EmissiveMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ApexVelocity/Materials/M_ApexEmissiveLight.M_ApexEmissiveLight"));
	if (!World || !CubeMesh || !EmissiveMat)
	{
		return;
	}

	GantryLightMIDs.Reset();
	for (int32 i = 0; i < 5; ++i)
	{
		const float Y = static_cast<float>(i - 2) * 195.0f;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AStaticMeshActor* PodLight = World->SpawnActor<AStaticMeshActor>(FVector(-102.0f, Y, 705.0f), FRotator::ZeroRotator, Params);
		if (PodLight)
		{
			UStaticMeshComponent* SMC = PodLight->GetStaticMeshComponent();
			SMC->SetMobility(EComponentMobility::Movable);
			SMC->SetStaticMesh(CubeMesh);
			SMC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			SMC->SetCastShadow(false);
			SMC->bAffectDistanceFieldLighting = false;
			SMC->bAffectDynamicIndirectLighting = false;
			PodLight->SetActorScale3D(FVector(0.10f, 0.56f, 0.56f));
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(EmissiveMat, this);
			if (MID)
			{
				MID->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(1.0f, 0.04f, 0.02f, 1.0f));
				MID->SetScalarParameterValue(TEXT("EmissiveStrength"), 0.2f);
				SMC->SetMaterial(0, MID);
				GantryLightMIDs.Add(MID);
			}
		}
	}
	LastSyncedGantryLights = -1;
}

void AApexGameModeBase::SyncGantryStartLights(int32 LitCount, bool bLightsOut)
{
	if (GantryLightMIDs.Num() == 0)
	{
		return;
	}
	if (LitCount == LastSyncedGantryLights && bLightsOut == bLastSyncedLightsOut)
	{
		return;
	}
	LastSyncedGantryLights = LitCount;
	bLastSyncedLightsOut = bLightsOut;

	for (int32 i = 0; i < GantryLightMIDs.Num(); ++i)
	{
		if (UMaterialInstanceDynamic* MID = GantryLightMIDs[i])
		{
			const bool bOn = (!bLightsOut && i < LitCount);
			MID->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(1.0f, 0.04f, 0.02f, 1.0f));
			MID->SetScalarParameterValue(TEXT("EmissiveStrength"), bOn ? 420.0f : 0.2f);
		}
	}
}

void AApexGameModeBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AApexGameStateBase* GS = GetGameState<AApexGameStateBase>();
	if (!GS)
	{
		return;
	}

	const EApexRacePhase CurrentPhase = GS->GetRacePhase();
	SyncVehicleLaunchLocks(GS->IsRaceStartLocked());
	SyncGantryStartLights(GS->GetCountdownLightsLit(), GS->AreLightsOut());

	if (CurrentPhase == EApexRacePhase::Countdown)
	{
		UpdateCountdown(DeltaSeconds);
	}

	const double WorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	if (GS->GetRacePhase() == EApexRacePhase::Racing)
	{
		GS->SetRaceTiming(RaceStartWorldTimeSeconds, WorldTime - RaceStartWorldTimeSeconds);

		if (!PendingVerificationScreenshotPath.IsEmpty())
		{
			FString CaptureCam;
			if (FParse::Value(FCommandLine::Get(), TEXT("CaptureCam="), CaptureCam))
			{
				if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
				{
					if (AApexFormulaVehicle* PlayerCar = Cast<AApexFormulaVehicle>(PC->GetPawn()))
					{
						if (CaptureCam.Equals(TEXT("Cockpit"), ESearchCase::IgnoreCase))
						{
							PlayerCar->SetCameraMode(EApexCameraMode::Cockpit);
						}
						else if (CaptureCam.Equals(TEXT("TCam"), ESearchCase::IgnoreCase))
						{
							PlayerCar->SetCameraMode(EApexCameraMode::TCam);
						}

						float CaptureSteer = 0.0f;
						if (FParse::Value(FCommandLine::Get(), TEXT("CaptureSteer="), CaptureSteer))
						{
							if (UApexVehicleMovementComponent* Move = PlayerCar->GetApexMovement())
							{
								Move->SetSteeringInput(FMath::Clamp(CaptureSteer, -1.0f, 1.0f));
							}
						}
					}
				}
			}

			if (!bVerificationScreenshotTaken && (WorldTime - RaceStartWorldTimeSeconds) >= 2.2)
			{
				bVerificationScreenshotTaken = true;
				FScreenshotRequest::RequestScreenshot(PendingVerificationScreenshotPath, true, false);
				UE_LOG(LogApexVelocity, Log, TEXT("Requested rendered verification screenshot: %s"), *PendingVerificationScreenshotPath);
			}
		}
	}

	EvaluateRaceProgress(WorldTime);
}

void AApexGameModeBase::RestartPlayer(AController* NewPlayer)
{
	if (NewPlayer && NewPlayer->GetPawn() == nullptr)
	{
		if (AApexTrackManager* TrackManager = FindOrInitializeTrackManager())
		{
			const FTransform GridTransform = TrackManager->GetGridSpawnTransform(NextGridSlotIndex++);
			RestartPlayerAtTransform(NewPlayer, GridTransform);
			if (AApexFormulaVehicle* Car = Cast<AApexFormulaVehicle>(NewPlayer->GetPawn()))
			{
				if (const AApexPlayerState* ApexPS = NewPlayer->GetPlayerState<AApexPlayerState>())
				{
					Car->SetReplicatedTeamLivery(ApexPS->GetSelectedTeamIndex());
				}
			}
			return;
		}
	}

	Super::RestartPlayer(NewPlayer);
}

void AApexGameModeBase::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	RegisterHumanPlayer(NewPlayer);
}

void AApexGameModeBase::RegisterHumanPlayer(APlayerController* NewPlayer)
{
	if (!NewPlayer)
	{
		return;
	}

	if (AApexPlayerState* ApexPS = NewPlayer->GetPlayerState<AApexPlayerState>())
	{
		ApexPS->SetConnectionStatus(EApexConnectionStatus::Connected);

		bool bHasExistingHost = false;
		for (const TWeakObjectPtr<AApexPlayerState>& Existing : RegisteredHumanPlayers)
		{
			if (Existing.IsValid() && Existing->IsSessionHost() && Existing->GetConnectionStatus() == EApexConnectionStatus::Connected)
			{
				bHasExistingHost = true;
				break;
			}
		}
		if (!bHasExistingHost)
		{
			ApexPS->SetSessionHost(true);
		}

		ApexPS->SetSelectedTeamIndex(NextLobbyTeamIndex++);
		RegisteredHumanPlayers.AddUnique(ApexPS);

		if (AApexFormulaVehicle* Car = Cast<AApexFormulaVehicle>(NewPlayer->GetPawn()))
		{
			Car->SetReplicatedTeamLivery(ApexPS->GetSelectedTeamIndex());
		}

		UE_LOG(LogApexVelocity, Log, TEXT("Player joined: %s (Host=%d, Team=%d)."),
			*ApexPS->GetPlayerName(), ApexPS->IsSessionHost() ? 1 : 0, ApexPS->GetSelectedTeamIndex());
	}

	RefreshLobbyRoster();
}

void AApexGameModeBase::Logout(AController* Exiting)
{
	HandlePlayerDisconnect(Exiting);
	Super::Logout(Exiting);
}

void AApexGameModeBase::HandlePlayerDisconnect(AController* Exiting)
{
	if (AApexPlayerState* ApexPS = Exiting ? Exiting->GetPlayerState<AApexPlayerState>() : nullptr)
	{
		const bool bWasHost = ApexPS->IsSessionHost();
		ApexPS->SetConnectionStatus(EApexConnectionStatus::Disconnected);
		ApexPS->SetLobbyReady(false);
		ApexPS->SetSessionHost(false);

		UE_LOG(LogApexVelocity, Log, TEXT("Player disconnected: %s (WasHost=%d)."),
			*ApexPS->GetPlayerName(), bWasHost ? 1 : 0);

		if (bWasHost)
		{
			for (const TWeakObjectPtr<AApexPlayerState>& Candidate : RegisteredHumanPlayers)
			{
				if (Candidate.IsValid() && Candidate.Get() != ApexPS && Candidate->GetConnectionStatus() == EApexConnectionStatus::Connected)
				{
					Candidate->SetSessionHost(true);
					UE_LOG(LogApexVelocity, Log, TEXT("Promoted new session host: %s."), *Candidate->GetPlayerName());
					break;
				}
			}
		}
	}

	RefreshLobbyRoster();

	if (const UWorld* World = GetWorld())
	{
		EvaluateRaceProgress(World->GetTimeSeconds());
	}
}

void AApexGameModeBase::StartRaceFromLobby()
{
	bStartInLobbyMode = false;
	if (AApexGameStateBase* GS = GetGameState<AApexGameStateBase>())
	{
		GS->SetLobbyMode(false, SessionDisplayName, MaxPlayers);
	}

	if (AIOpponentCount > 0)
	{
		SpawnAIOpponents();
	}

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AApexFormulaVehicle> It(World); It; ++It)
		{
			if (const AApexPlayerState* ApexPS = It->GetPlayerState<AApexPlayerState>())
			{
				It->SetReplicatedTeamLivery(ApexPS->GetSelectedTeamIndex());
			}
		}
	}

	RefreshLobbyRoster();
	StartRaceCountdown();
	UE_LOG(LogApexVelocity, Log, TEXT("Multiplayer race started from lobby (%d connected humans, %d AI)."),
		GetGameState<AApexGameStateBase>() ? GetGameState<AApexGameStateBase>()->GetConnectedHumanCount() : 0,
		AIOpponentCount);
}

void AApexGameModeBase::RefreshLobbyRoster()
{
	AApexGameStateBase* GS = GetGameState<AApexGameStateBase>();
	if (!GS)
	{
		return;
	}

	TArray<FApexLobbyPlayerEntry> Entries;
	for (int32 i = RegisteredHumanPlayers.Num() - 1; i >= 0; --i)
	{
		AApexPlayerState* PS = RegisteredHumanPlayers[i].Get();
		if (!PS)
		{
			RegisteredHumanPlayers.RemoveAt(i);
			continue;
		}
		FApexLobbyPlayerEntry Entry;
		Entry.PlayerId = PS->GetPlayerId();
		Entry.PlayerName = PS->GetPlayerName();
		Entry.bIsHost = PS->IsSessionHost();
		Entry.bIsReady = PS->IsLobbyReady();
		Entry.SelectedTeamIndex = PS->GetSelectedTeamIndex();
		Entry.ConnectionStatus = PS->GetConnectionStatus();
		Entry.PingMs = PS->GetPingInMilliseconds();
		Entries.Add(Entry);
	}

	GS->SetLobbyPlayers(Entries);
}

void AApexGameModeBase::SetTotalRaceLaps(int32 NewTotalRaceLaps)
{
	TotalRaceLaps = FMath::Max(1, NewTotalRaceLaps);
	if (AApexGameStateBase* GS = GetGameState<AApexGameStateBase>())
	{
		GS->SetTotalRaceLaps(TotalRaceLaps);
	}
}

void AApexGameModeBase::SetAIOpponentCount(int32 NewAICount)
{
	AIOpponentCount = FMath::Clamp(NewAICount, 0, 19);
}

void AApexGameModeBase::SetAIDifficulty(EApexAIDifficulty NewDifficulty)
{
	AIDifficulty = NewDifficulty;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AApexAIController> It(World); It; ++It)
		{
			It->SetDifficulty(NewDifficulty);
		}
	}
}

void AApexGameModeBase::SpawnAIOpponents()
{
	if (bAISpawnedForSession || AIOpponentCount <= 0)
	{
		return;
	}

	UWorld* World = GetWorld();
	AApexTrackManager* TrackManager = FindOrInitializeTrackManager();
	if (!World || !TrackManager)
	{
		return;
	}

	UClass* ResolvedVehicleClass = AIVehicleClass.Get();
	if (!ResolvedVehicleClass)
	{
		if (DefaultPawnClass && DefaultPawnClass->IsChildOf(AApexFormulaVehicle::StaticClass()))
		{
			ResolvedVehicleClass = DefaultPawnClass.Get();
		}
		else
		{
			ResolvedVehicleClass = AApexFormulaVehicle::StaticClass();
		}
	}

	UClass* ResolvedAIControllerClass = AIControllerClass.Get()
		? AIControllerClass.Get()
		: AApexAIController::StaticClass();

	USkeletalMesh* FallbackMesh = LoadObject<USkeletalMesh>(
		nullptr,
		TEXT("/Game/ApexVelocity/Vehicles/SKM_ApexFormulaCar.SKM_ApexFormulaCar"));

	FActorSpawnParameters VehicleSpawnParams;
	VehicleSpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	FActorSpawnParameters ControllerSpawnParams;
	ControllerSpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (int32 i = 0; i < AIOpponentCount; ++i)
	{
		const FTransform GridTransform = TrackManager->GetGridSpawnTransform(NextGridSlotIndex++);
		AApexFormulaVehicle* AIVehicle = World->SpawnActor<AApexFormulaVehicle>(
			ResolvedVehicleClass,
			GridTransform.GetLocation(),
			GridTransform.GetRotation().Rotator(),
			VehicleSpawnParams);

		if (!AIVehicle)
		{
			continue;
		}

		if (USkeletalMeshComponent* MeshComp = AIVehicle->GetMesh())
		{
			if (MeshComp->GetSkinnedAsset() == nullptr && FallbackMesh)
			{
				MeshComp->SetSkeletalMesh(FallbackMesh);
				if (UApexVehicleMovementComponent* Movement = AIVehicle->GetApexMovement())
				{
					Movement->RecreatePhysicsState();
				}
			}
		}

		if (UApexLapTimingComponent* TimingComp = AIVehicle->GetLapTimingComponent())
		{
			TimingComp->ConfigureCheckpoints(TrackManager->GetTotalCheckpoints());
		}
		if (UApexVehicleVisualsComponent* VisualsComp = AIVehicle->GetVehicleVisualsComponent())
		{
			VisualsComp->ApplyTeamLivery(i + 1);
		}

		AApexAIController* AIController = World->SpawnActor<AApexAIController>(
			ResolvedAIControllerClass,
			GridTransform.GetLocation(),
			GridTransform.GetRotation().Rotator(),
			ControllerSpawnParams);

		if (AIController)
		{
			AIController->SetAIDriverName(GetAIDriverDisplayName(i));
			AIController->SetDifficulty(AIDifficulty);
			AIController->Possess(AIVehicle);
		}
	}

	bAISpawnedForSession = true;
}

void AApexGameModeBase::StartRaceCountdown()
{
	CountdownElapsedSeconds = 0.0f;
	RaceStartWorldTimeSeconds = 0.0;
	NonPlayerFinishRecords.Reset();

	if (AApexGameStateBase* GS = GetGameState<AApexGameStateBase>())
	{
		GS->SetTotalRaceLaps(TotalRaceLaps);
		GS->SetCountdownLightsState(0, false);
		GS->SetRaceTiming(0.0, 0.0);
		GS->SetRacePhase(EApexRacePhase::Countdown);
	}

	SyncVehicleLaunchLocks(true);

	const double WorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	EvaluateRaceProgress(WorldTime);
	UE_LOG(LogApexVelocity, Log, TEXT("Race countdown initiated (%d laps)."), TotalRaceLaps);
}

void AApexGameModeBase::ForceLightsOut()
{
	TransitionToRacing();
}

void AApexGameModeBase::RestartCurrentRace()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	AApexTrackManager* TrackManager = FindOrInitializeTrackManager();
	NextGridSlotIndex = 0;

	for (TActorIterator<APawn> It(World); It; ++It)
	{
		APawn* Pawn = *It;
		if (!Pawn || !Pawn->FindComponentByClass<UApexLapTimingComponent>())
		{
			continue;
		}

		if (TrackManager)
		{
			const FTransform GridTransform = TrackManager->GetGridSpawnTransform(NextGridSlotIndex++);
			Pawn->SetActorLocationAndRotation(
				GridTransform.GetLocation(),
				GridTransform.GetRotation().Rotator(),
				false,
				nullptr,
				ETeleportType::TeleportPhysics);
		}

		if (AApexFormulaVehicle* Vehicle = Cast<AApexFormulaVehicle>(Pawn))
		{
			if (UApexVehicleMovementComponent* Movement = Vehicle->GetApexMovement())
			{
				Movement->StopMovementImmediately();
				Movement->SetDRSEnabled(false);
				Movement->SetRaceStartLocked(true);
			}
			if (USkeletalMeshComponent* MeshComp = Vehicle->GetMesh())
			{
				MeshComp->SetPhysicsLinearVelocity(FVector::ZeroVector);
				MeshComp->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
			}
		}

		if (AApexAIController* AIController = Cast<AApexAIController>(Pawn->GetController()))
		{
			AIController->ResetAIState();
		}

		if (UApexLapTimingComponent* TimingComp = Pawn->FindComponentByClass<UApexLapTimingComponent>())
		{
			if (TrackManager)
			{
				TimingComp->ConfigureCheckpoints(TrackManager->GetTotalCheckpoints());
			}
			else
			{
				TimingComp->ResetTiming();
			}
		}

		if (UApexTrackLimitsComponent* LimitsComp = Pawn->FindComponentByClass<UApexTrackLimitsComponent>())
		{
			LimitsComp->ResetTrackLimitsState();
		}

		if (AApexPlayerState* ApexPS = Pawn->GetPlayerState<AApexPlayerState>())
		{
			ApexPS->ResetRaceStats();
		}
	}

	StartRaceCountdown();
}

void AApexGameModeBase::UpdateCountdown(float DeltaSeconds)
{
	AApexGameStateBase* GS = GetGameState<AApexGameStateBase>();
	if (!GS)
	{
		return;
	}

	CountdownElapsedSeconds += FMath::Max(0.0f, DeltaSeconds);

	const float Interval = FMath::Max(0.05f, CountdownLightIntervalSeconds);
	const int32 LitLights = FMath::Clamp(FMath::FloorToInt(CountdownElapsedSeconds / Interval), 0, 5);
	GS->SetCountdownLightsState(LitLights, false);

	const float LightsOutThreshold = (5.0f * Interval) + FMath::Max(0.0f, LightsOutHoldDelaySeconds);
	if (CountdownElapsedSeconds >= LightsOutThreshold)
	{
		TransitionToRacing();
	}
}

void AApexGameModeBase::TransitionToRacing()
{
	AApexGameStateBase* GS = GetGameState<AApexGameStateBase>();
	if (!GS)
	{
		return;
	}

	const double WorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	RaceStartWorldTimeSeconds = WorldTime;

	GS->SetCountdownLightsState(0, true);
	GS->SetRaceTiming(RaceStartWorldTimeSeconds, 0.0);
	GS->SetRacePhase(EApexRacePhase::Racing);

	SyncVehicleLaunchLocks(false);
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AApexFormulaVehicle> It(World); It; ++It)
		{
			if (UApexVehicleMovementComponent* Movement = It->GetApexMovement())
			{
				if (Movement->GetCurrentGear() <= 0)
				{
					Movement->SetTargetGear(1, true);
				}
			}
		}
	}
	EvaluateRaceProgress(WorldTime);

	UE_LOG(LogApexVelocity, Log, TEXT("LIGHTS OUT! Race started at %.3fs."), RaceStartWorldTimeSeconds);
}

void AApexGameModeBase::EvaluateRaceProgress(double WorldTimeSeconds)
{
	UWorld* World = GetWorld();
	AApexGameStateBase* GS = GetGameState<AApexGameStateBase>();
	if (!World || !GS)
	{
		return;
	}

	AApexTrackSpline* TrackSpline = nullptr;
	for (TActorIterator<AApexTrackSpline> It(World); It; ++It)
	{
		TrackSpline = *It;
		break;
	}

	const double TrackLengthCm = TrackSpline ? static_cast<double>(TrackSpline->GetTrackLengthCm()) : 100000.0;
	const double RaceElapsed = FMath::Max(0.0, WorldTimeSeconds - RaceStartWorldTimeSeconds);

	TArray<FApexDriverStanding> UnsortedStandings;
	int32 FinishedDrivers = 0;
	int32 HumanDrivers = 0;
	int32 FinishedHumanDrivers = 0;
	double MaxSpeedMS = 30.0;

	for (TActorIterator<APawn> It(World); It; ++It)
	{
		APawn* Pawn = *It;
		if (!Pawn)
		{
			continue;
		}

		UApexLapTimingComponent* TimingComp = Pawn->FindComponentByClass<UApexLapTimingComponent>();
		if (!TimingComp)
		{
			continue;
		}

		AApexPlayerState* ApexPS = Pawn->GetPlayerState<AApexPlayerState>();
		UApexTrackLimitsComponent* LimitsComp = Pawn->FindComponentByClass<UApexTrackLimitsComponent>();
		const bool bIsDisconnected = ApexPS && (ApexPS->GetConnectionStatus() == EApexConnectionStatus::Disconnected);
		const bool bIsHuman = !bIsDisconnected && Pawn->GetController() && Pawn->GetController()->IsPlayerController();
		if (bIsHuman)
		{
			++HumanDrivers;
		}

		const int32 CompletedLaps = TimingComp->GetCompletedLapsCount();
		const int32 CurrentLap = TimingComp->GetCurrentLap();
		const int32 NextCP = TimingComp->GetNextExpectedCheckpoint();
		const int32 TotalCP = FMath::Max(2, TimingComp->GetTotalCheckpoints());
		const float PenaltySeconds = ApexPS
			? ApexPS->GetTotalPenaltySeconds()
			: (LimitsComp ? LimitsComp->GetAccumulatedPenaltySeconds() : 0.0f);

		// Check race completion for this vehicle
		bool bDriverFinished = false;
		double RawFinishTime = 0.0;
		if (ApexPS)
		{
			if (!ApexPS->HasFinishedRace() && GS->GetRacePhase() == EApexRacePhase::Racing && CompletedLaps >= TotalRaceLaps)
			{
				ApexPS->MarkRaceFinished(RaceElapsed);
				UE_LOG(LogApexVelocity, Log, TEXT("%s finished %d-lap race in %.3fs (+%.1fs penalty)."),
					*ApexPS->GetPlayerName(), TotalRaceLaps, RaceElapsed, PenaltySeconds);
			}
			bDriverFinished = ApexPS->HasFinishedRace();
			RawFinishTime = ApexPS->GetFinishRaceTimeSeconds();
		}
		else
		{
			FNonPlayerFinishRecord& FinishRecord = NonPlayerFinishRecords.FindOrAdd(Pawn);
			if (!FinishRecord.bFinished && GS->GetRacePhase() == EApexRacePhase::Racing && CompletedLaps >= TotalRaceLaps)
			{
				FinishRecord.bFinished = true;
				FinishRecord.RawFinishTimeSeconds = RaceElapsed;
			}
			bDriverFinished = FinishRecord.bFinished;
			RawFinishTime = FinishRecord.RawFinishTimeSeconds;
		}

		if (bDriverFinished)
		{
			++FinishedDrivers;
			if (bIsHuman)
			{
				++FinishedHumanDrivers;
			}
		}

		// Compute monotonic spline progress across the closed-loop finish seam
		const double RawDistanceCm = TrackSpline ? static_cast<double>(TrackSpline->GetDistanceAlongTrack(Pawn->GetActorLocation())) : 0.0;
		double ProgressScore = 0.0;
		if (CurrentLap == 0)
		{
			const double GridSignedDist = (RawDistanceCm > TrackLengthCm * 0.5)
				? (RawDistanceCm - TrackLengthCm)
				: RawDistanceCm;
			ProgressScore = GridSignedDist;
		}
		else
		{
			const int32 CompletedSectorsInLap = (NextCP == 0) ? (TotalCP - 1) : FMath::Max(0, NextCP - 1);
			double LapDistCm = RawDistanceCm;
			if (CompletedSectorsInLap == 0 && RawDistanceCm > TrackLengthCm * 0.85)
			{
				LapDistCm = 0.0;
			}
			else if (CompletedSectorsInLap == TotalCP - 1 && RawDistanceCm < TrackLengthCm * 0.15)
			{
				LapDistCm = TrackLengthCm;
			}

			ProgressScore = (static_cast<double>(CompletedLaps) * (TrackLengthCm + 1000.0)) + LapDistCm;
		}

		const double SpeedMS = FMath::Max(0.0, static_cast<double>(Pawn->GetVelocity().Size()) * 0.01);
		MaxSpeedMS = FMath::Max(MaxSpeedMS, SpeedMS);

		FApexDriverStanding Entry;
		Entry.DriverName = ApexPS ? ApexPS->GetPlayerName() : Pawn->GetName();
		if (Entry.DriverName.IsEmpty())
		{
			Entry.DriverName = Pawn->GetName();
		}
		Entry.PlayerId = ApexPS ? ApexPS->GetPlayerId() : INDEX_NONE;
		Entry.PlayerState = ApexPS;
		Entry.CurrentLap = CurrentLap;
		Entry.CompletedLaps = CompletedLaps;
		Entry.NextCheckpointIndex = NextCP;
		Entry.TrackProgressScore = ProgressScore;
		Entry.BestLapTimeSeconds = TimingComp->GetBestLapTime();
		Entry.LastLapTimeSeconds = TimingComp->GetLastLapTime();
		Entry.PenaltySeconds = PenaltySeconds;
		Entry.bFinished = bDriverFinished;
		Entry.TotalRaceTimeSeconds = bDriverFinished ? RawFinishTime : RaceElapsed;
		Entry.EffectiveRaceTimeSeconds = Entry.TotalRaceTimeSeconds + static_cast<double>(PenaltySeconds);
		UnsortedStandings.Add(Entry);
	}

	UnsortedStandings.Sort([](const FApexDriverStanding& A, const FApexDriverStanding& B)
	{
		if (A.bFinished != B.bFinished)
		{
			return A.bFinished;
		}
		if (A.bFinished)
		{
			return A.EffectiveRaceTimeSeconds < B.EffectiveRaceTimeSeconds;
		}
		return A.TrackProgressScore > B.TrackProgressScore;
	});

	for (int32 Index = 0; Index < UnsortedStandings.Num(); ++Index)
	{
		FApexDriverStanding& Entry = UnsortedStandings[Index];
		Entry.Position = Index + 1;

		if (Index == 0)
		{
			Entry.GapToLeaderSeconds = 0.0;
			Entry.IntervalAheadSeconds = 0.0;
		}
		else
		{
			const FApexDriverStanding& Leader = UnsortedStandings[0];
			const FApexDriverStanding& Ahead = UnsortedStandings[Index - 1];
			if (Entry.bFinished && Leader.bFinished)
			{
				Entry.GapToLeaderSeconds = FMath::Max(0.0, Entry.EffectiveRaceTimeSeconds - Leader.EffectiveRaceTimeSeconds);
				Entry.IntervalAheadSeconds = FMath::Max(0.0, Entry.EffectiveRaceTimeSeconds - Ahead.EffectiveRaceTimeSeconds);
			}
			else
			{
				const double GapMeters = FMath::Max(0.0, (Leader.TrackProgressScore - Entry.TrackProgressScore) * 0.01);
				const double AheadMeters = FMath::Max(0.0, (Ahead.TrackProgressScore - Entry.TrackProgressScore) * 0.01);
				Entry.GapToLeaderSeconds = GapMeters / MaxSpeedMS;
				Entry.IntervalAheadSeconds = AheadMeters / MaxSpeedMS;
			}
		}

		if (Entry.PlayerState)
		{
			Entry.PlayerState->SetRacePosition(Entry.Position);
		}
	}

	GS->SetStandings(UnsortedStandings);

	const bool bAllHumansFinished = (HumanDrivers > 0) && (FinishedHumanDrivers == HumanDrivers);
	const bool bAllDriversFinished = (UnsortedStandings.Num() > 0) && (FinishedDrivers == UnsortedStandings.Num());
	if (GS->GetRacePhase() == EApexRacePhase::Racing && (bAllHumansFinished || bAllDriversFinished))
	{
		GS->SetRaceTiming(RaceStartWorldTimeSeconds, RaceElapsed);
		GS->SetRacePhase(EApexRacePhase::Finished);
		UE_LOG(LogApexVelocity, Log, TEXT("Race finished! Winner: %s (Effective Time: %.3fs)."),
			*UnsortedStandings[0].DriverName, UnsortedStandings[0].EffectiveRaceTimeSeconds);
	}
}

AApexTrackManager* AApexGameModeBase::FindOrInitializeTrackManager() const
{
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AApexTrackManager> It(World); It; ++It)
		{
			AApexTrackManager* Manager = *It;
			Manager->InitializeCircuit();
			return Manager;
		}
	}
	return nullptr;
}

void AApexGameModeBase::SyncVehicleLaunchLocks(bool bLocked) const
{
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AApexFormulaVehicle> It(World); It; ++It)
		{
			if (UApexVehicleMovementComponent* Movement = It->GetApexMovement())
			{
				Movement->SetRaceStartLocked(bLocked);
			}
		}
	}
}
