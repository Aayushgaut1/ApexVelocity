#pragma once

#include "CoreMinimal.h"
#include "Expansion/ApexExpansionTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ApexCircuitCatalog.generated.h"

/**
 * Catalog providing six international-inspired Formula circuit layouts and metadata.
 */
UCLASS()
class APEXVELOCITY_API UApexCircuitCatalog : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Returns all 6 championship circuit definitions in calendar order. */
	UFUNCTION(BlueprintPure, Category = "Apex|Circuits")
	static TArray<FApexCircuitDefinition> GetAllCircuits();

	/** Returns the circuit definition matching CircuitId. */
	UFUNCTION(BlueprintPure, Category = "Apex|Circuits")
	static FApexCircuitDefinition GetCircuitDefinition(EApexCircuitId CircuitId);

	/** Parses a URL option string (e.g., "MonzaAutodromo") into an EApexCircuitId. */
	UFUNCTION(BlueprintPure, Category = "Apex|Circuits")
	static bool ParseCircuitId(const FString& Name, EApexCircuitId& OutCircuitId);
};
