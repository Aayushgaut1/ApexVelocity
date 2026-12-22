#pragma once

#include "CoreMinimal.h"
#include "Expansion/ApexExpansionTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ApexCarCatalog.generated.h"

/**
 * Catalog providing selectable Formula car aero/powertrain specs and liveries.
 */
UCLASS()
class APEXVELOCITY_API UApexCarCatalog : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Apex|Cars")
	static TArray<FApexCarSpecDefinition> GetAllCarSpecs();

	UFUNCTION(BlueprintPure, Category = "Apex|Cars")
	static FApexCarSpecDefinition GetCarSpec(EApexCarSpecId SpecId);
};
