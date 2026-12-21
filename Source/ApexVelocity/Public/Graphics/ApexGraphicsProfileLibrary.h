#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Graphics/ApexGraphicsTypes.h"
#include "ApexGraphicsProfileLibrary.generated.h"

/**
 * Blueprint & C++ utility for applying hardware-tuned Lumen/Nanite/TSR scalability presets
 * and reading live rendering profiler metrics.
 */
UCLASS()
class APEXVELOCITY_API UApexGraphicsProfileLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Applies scalability CVars tuned for RTX 4060 Laptop (8 GB VRAM) targets. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Graphics", meta = (WorldContext = "WorldContextObject"))
	static void ApplyGraphicsQualityPreset(const UObject* WorldContextObject, EApexGraphicsQualityPreset Preset);

	/** Reads active rendering console variables, weather wetness, and skid mark buffer usage. */
	UFUNCTION(BlueprintPure, Category = "Apex|Graphics", meta = (WorldContext = "WorldContextObject"))
	static FApexGraphicsPerformanceSnapshot GetGraphicsPerformanceSnapshot(const UObject* WorldContextObject);

private:
	static EApexGraphicsQualityPreset CurrentQualityPreset;
};
