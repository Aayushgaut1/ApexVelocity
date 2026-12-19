#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ApexGameModeBase.generated.h"

/**
 * Base authoritative game mode for Apex Velocity sessions.
 * Extended in Phase 5 (Racing System) and Phase 8 (Multiplayer).
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API AApexGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	AApexGameModeBase();

	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;

private:
	int32 NextGridSlotIndex = 0;
};
