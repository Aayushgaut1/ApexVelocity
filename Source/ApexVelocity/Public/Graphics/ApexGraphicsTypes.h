#pragma once

#include "CoreMinimal.h"
#include "ApexGraphicsTypes.generated.h"

/**
 * Dynamic track/sky weather states supported by AApexWeatherManager.
 */
UENUM(BlueprintType)
enum class EApexWeatherCondition : uint8
{
	Clear      UMETA(DisplayName = "Clear / Dry"),
	Overcast   UMETA(DisplayName = "Overcast / Cloudy"),
	LightRain  UMETA(DisplayName = "Light Rain"),
	HeavyRain  UMETA(DisplayName = "Heavy Rain / Wet")
};

/**
 * Scalability quality presets calibrated for RTX 4060 Laptop (8 GB VRAM) and Desktop GPUs.
 */
UENUM(BlueprintType)
enum class EApexGraphicsQualityPreset : uint8
{
	Medium    UMETA(DisplayName = "Balanced (60+ FPS 1440p)"),
	High      UMETA(DisplayName = "High (60 FPS 1080p Lumen+VSM)"),
	ApexUltra UMETA(DisplayName = "Ultra (High Lumen + TSR Native)")
};

/**
 * Runtime rendering & VRAM telemetry snapshot for profiling and diagnostics.
 */
USTRUCT(BlueprintType)
struct APEXVELOCITY_API FApexGraphicsPerformanceSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Graphics")
	EApexGraphicsQualityPreset QualityPreset = EApexGraphicsQualityPreset::High;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Graphics")
	int32 StreamingPoolSizeMB = 3072;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Graphics")
	float ScreenPercentage = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Graphics")
	bool bSoftwareLumenEnabled = true;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Graphics")
	bool bVirtualShadowMapsEnabled = true;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Graphics")
	bool bNaniteEnabled = true;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Graphics")
	bool bTSREnabled = true;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Graphics")
	float ActiveWetness = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Graphics")
	int32 ActiveSkidMarkQuads = 0;
};
