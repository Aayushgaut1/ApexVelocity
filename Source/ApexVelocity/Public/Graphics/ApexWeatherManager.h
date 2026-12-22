#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Graphics/ApexGraphicsTypes.h"
#include "ApexWeatherManager.generated.h"

class UMaterialParameterCollection;
class UNiagaraComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
	FOnApexWeatherUpdated,
	EApexWeatherCondition, Condition,
	float, Wetness,
	float, RainIntensity);

/**
 * Controls dynamic Formula circuit weather, driving MPC_ApexWeather wetness,
 * Niagara rain precipitation, sun/fog atmosphere modulation, and wet tire grip scaling.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API AApexWeatherManager : public AActor
{
	GENERATED_BODY()

public:
	AApexWeatherManager();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Transitions weather state smoothly over TransitionSeconds (0 = immediate). */
	UFUNCTION(BlueprintCallable, Category = "Apex|Weather")
	void SetWeatherCondition(EApexWeatherCondition NewCondition, float TransitionSeconds = 4.0f);

	/** Enables dynamic multi-stage weather evolution during a race. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Weather")
	void EnableDynamicWeatherCycle(bool bEnable, float StageIntervalSeconds = 45.0f);

	/** Advances to the next stage in the dynamic weather cycle immediately. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Weather")
	void AdvanceWeatherStage(float TransitionSeconds = 8.0f);

	UFUNCTION(BlueprintPure, Category = "Apex|Weather")
	bool IsDynamicWeatherCycleEnabled() const { return bDynamicWeatherEnabled; }

	UFUNCTION(BlueprintPure, Category = "Apex|Weather")
	EApexWeatherCondition GetWeatherCondition() const { return CurrentCondition; }

	UFUNCTION(BlueprintPure, Category = "Apex|Weather")
	float GetCurrentWetness() const { return CurrentWetness; }

	UFUNCTION(BlueprintPure, Category = "Apex|Weather")
	float GetCurrentRainIntensity() const { return CurrentRainIntensity; }

	UFUNCTION(BlueprintPure, Category = "Apex|Weather")
	float GetWetTrackGripScale() const;

	UPROPERTY(BlueprintAssignable, Category = "Apex|Weather")
	FOnApexWeatherUpdated OnWeatherUpdated;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|Weather")
	EApexWeatherCondition InitialWeather = EApexWeatherCondition::Clear;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> RainPrecipitationNiagara;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialParameterCollection> WeatherMPC;

private:
	void ApplyWeatherOutputsToWorld();

	EApexWeatherCondition CurrentCondition = EApexWeatherCondition::Clear;
	float CurrentWetness = 0.0f;
	float TargetWetness = 0.0f;
	float CurrentRainIntensity = 0.0f;
	float TargetRainIntensity = 0.0f;
	float ActiveTransitionRate = 0.5f;
	bool bDynamicWeatherEnabled = false;
	float DynamicStageIntervalSeconds = 45.0f;
	float DynamicStageElapsedSeconds = 0.0f;
	int32 DynamicStageIndex = 0;
};
