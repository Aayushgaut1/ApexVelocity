#include "Core/ApexGameModeBase.h"
#include "ApexVelocity.h"
#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerController.h"
#include "Core/ApexPlayerState.h"

AApexGameModeBase::AApexGameModeBase()
{
	GameStateClass = AApexGameStateBase::StaticClass();
	PlayerControllerClass = AApexPlayerController::StaticClass();
	PlayerStateClass = AApexPlayerState::StaticClass();
}

void AApexGameModeBase::StartPlay()
{
	Super::StartPlay();

	UE_LOG(LogApexVelocity, Log, TEXT("ApexGameModeBase::StartPlay initialized."));
}
