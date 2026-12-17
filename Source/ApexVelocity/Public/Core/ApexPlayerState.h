#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "ApexPlayerState.generated.h"

/**
 * Replicated per-driver state for Apex Velocity.
 * Will store lap times, sector splits, race position, and penalties in Phase 5/8.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API AApexPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AApexPlayerState();
};
