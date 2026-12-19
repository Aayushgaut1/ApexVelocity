#include "Core/ApexGameModeBase.h"
#include "ApexVelocity.h"
#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerController.h"
#include "Core/ApexPlayerState.h"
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
	Super::StartPlay();

	UE_LOG(LogApexVelocity, Log, TEXT("ApexGameModeBase::StartPlay initialized."));
}
