#include "Core/ApexPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"

AApexPlayerController::AApexPlayerController()
{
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
}
