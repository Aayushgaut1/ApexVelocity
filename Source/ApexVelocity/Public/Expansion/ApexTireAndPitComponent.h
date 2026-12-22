#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Expansion/ApexExpansionTypes.h"
#include "ApexTireAndPitComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnApexPitStopCompleted, EApexTireCompound, NewCompound);

/**
 * Simulates Formula tire compound characteristics, wear degradation, thermal window,
 * pit speed limiter (80 km/h), and timed pit stops (2.4s tire change).
 */
UCLASS(ClassGroup = (Expansion), meta = (BlueprintSpawnableComponent))
class APEXVELOCITY_API UApexTireAndPitComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UApexTireAndPitComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Immediately fits a fresh set of tires of the requested compound (100% health). */
	UFUNCTION(BlueprintCallable, Category = "Apex|Tires")
	void FitTireCompound(EApexTireCompound NewCompound);

	/** Advances wear, temperature, and compound grip simulation explicitly (useful for tests). */
	UFUNCTION(BlueprintCallable, Category = "Apex|Tires")
	void SimulateTireStep(float SpeedKMH, float LateralG, float Wetness, float DeltaSeconds);

	/** Requests a pit stop and target compound for the next pit box entry. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Pit")
	void RequestPitStop(EApexTireCompound TargetCompound);

	/** Starts a timed pit stop immediately (sets speed limiter, holds car briefly for tire change). */
	UFUNCTION(BlueprintCallable, Category = "Apex|Pit")
	void BeginPitStop();

	/** Finishes the active pit stop, fits fresh target compound, and increments PitStopsCompleted. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Pit")
	void CompletePitStop();

	UFUNCTION(BlueprintCallable, Category = "Apex|Pit")
	void SetPitSpeedLimiterEnabled(bool bEnable) { bPitSpeedLimiterActive = bEnable; }

	UFUNCTION(BlueprintPure, Category = "Apex|Tires")
	EApexTireCompound GetCurrentCompound() const { return CurrentCompound; }

	UFUNCTION(BlueprintPure, Category = "Apex|Tires")
	EApexTireCompound GetNextPitCompound() const { return NextPitCompound; }

	UFUNCTION(BlueprintPure, Category = "Apex|Tires")
	float GetTireHealthPct() const { return TireHealthPct; }

	UFUNCTION(BlueprintPure, Category = "Apex|Tires")
	float GetTireTemperatureC() const { return TireTemperatureC; }

	UFUNCTION(BlueprintPure, Category = "Apex|Tires")
	float GetCurrentGripMultiplier() const { return CurrentGripMultiplier; }

	UFUNCTION(BlueprintPure, Category = "Apex|Pit")
	bool IsPitStopRequested() const { return bPitStopRequested; }

	UFUNCTION(BlueprintPure, Category = "Apex|Pit")
	bool IsInPitStop() const { return bIsInPitStop; }

	UFUNCTION(BlueprintPure, Category = "Apex|Pit")
	bool IsPitSpeedLimiterActive() const { return bPitSpeedLimiterActive; }

	UFUNCTION(BlueprintPure, Category = "Apex|Pit")
	float GetPitSpeedLimitKMH() const { return PitSpeedLimitKMH; }

	UFUNCTION(BlueprintPure, Category = "Apex|Pit")
	int32 GetPitStopsCompleted() const { return PitStopsCompleted; }

	UFUNCTION(BlueprintPure, Category = "Apex|Tires")
	static FString GetCompoundShortLabel(EApexTireCompound Compound);

	UFUNCTION(BlueprintPure, Category = "Apex|Tires")
	static float ComputeCompoundGripForWetness(EApexTireCompound Compound, float Wetness);

	UPROPERTY(BlueprintAssignable, Category = "Apex|Pit")
	FOnApexPitStopCompleted OnPitStopCompleted;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Pit", meta = (ClampMin = "0.5"))
	float PitStopDurationSeconds = 2.4f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|Pit", meta = (ClampMin = "40.0"))
	float PitSpeedLimitKMH = 80.0f;

private:
	void PushGripToVehicleMovement();

	EApexTireCompound CurrentCompound = EApexTireCompound::Medium;
	EApexTireCompound NextPitCompound = EApexTireCompound::Soft;
	float TireHealthPct = 100.0f;
	float TireTemperatureC = 82.0f;
	float CurrentGripMultiplier = 1.0f;
	bool bPitStopRequested = false;
	bool bIsInPitStop = false;
	bool bPitSpeedLimiterActive = false;
	float PitStopRemainingSeconds = 0.0f;
	int32 PitStopsCompleted = 0;
};
