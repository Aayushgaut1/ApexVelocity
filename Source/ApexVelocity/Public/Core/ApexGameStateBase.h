#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "ApexGameStateBase.generated.h"

/**
 * Replicated session state for Apex Velocity.
 * Will host race phase, lap count, and server timing state in Phase 5/8.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API AApexGameStateBase : public AGameStateBase
{
	GENERATED_BODY()

public:
	AApexGameStateBase();
};
