#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ApexPlayerController.generated.h"

class UInputMappingContext;

/**
 * Base player controller for Apex Velocity supporting Enhanced Input contexts.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API AApexPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AApexPlayerController();

protected:
	virtual void BeginPlay() override;

	/** Default Enhanced Input mapping context applied on local player startup. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultInputMappingContext;
};
