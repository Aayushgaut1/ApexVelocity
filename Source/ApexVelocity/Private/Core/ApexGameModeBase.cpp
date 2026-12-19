#include "Core/ApexGameModeBase.h"
#include "ApexVelocity.h"
#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerController.h"
#include "Core/ApexPlayerState.h"
#include "EngineUtils.h"
#include "Track/ApexTrackManager.h"
#include "Vehicle/ApexFormulaVehicle.h"

AApexGameModeBase::AApexGameModeBase()
{
	GameStateClass = AApexGameStateBase::StaticClass();
	PlayerControllerClass = AApexPlayerController::StaticClass();
	PlayerStateClass = AApexPlayerState::StaticClass();
	DefaultPawnClass = AApexFormulaVehicle::StaticClass();
}

void AApexGameModeBase::StartPlay()
{
	NextGridSlotIndex = 0;
	Super::StartPlay();

	UE_LOG(LogApexVelocity, Log, TEXT("ApexGameModeBase::StartPlay initialized."));
}

void AApexGameModeBase::RestartPlayer(AController* NewPlayer)
{
	if (NewPlayer && NewPlayer->GetPawn() == nullptr)
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<AApexTrackManager> It(World); It; ++It)
			{
				AApexTrackManager* TrackManager = *It;
				TrackManager->InitializeCircuit();
				const FTransform GridTransform = TrackManager->GetGridSpawnTransform(NextGridSlotIndex++);
				RestartPlayerAtTransform(NewPlayer, GridTransform);
				return;
			}
		}
	}

	Super::RestartPlayer(NewPlayer);
}
