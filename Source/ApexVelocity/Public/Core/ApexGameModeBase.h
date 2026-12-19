#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Racing/ApexRaceTypes.h"
#include "ApexGameModeBase.generated.h"

class AApexFormulaVehicle;
class AApexTrackManager;

/**
 * Authoritative game mode for Apex Velocity sessions.
 * Drives starting grid spawns, lights-out race countdown, live standings,
 * configurable lap counts, finish classification, and race restarts.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API AApexGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	AApexGameModeBase();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void RestartPlayer(AController* NewPlayer) override;

	/** Sets the target number of laps for the race (>= 1) and syncs GameState. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Race")
	void SetTotalRaceLaps(int32 NewTotalRaceLaps);

	UFUNCTION(BlueprintPure, Category = "Apex|Race")
	int32 GetTotalRaceLaps() const { return TotalRaceLaps; }

	/** Begins the 5-light Formula start countdown sequence and locks vehicles on the grid. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Race")
	void StartRaceCountdown();

	/** Immediately triggers Lights Out and transitions to EApexRacePhase::Racing. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Race")
	void ForceLightsOut();

	/** Resets vehicles to grid slots, clears timing/penalties, and restarts the countdown. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Race")
	void RestartCurrentRace();

	/** Manually evaluates race standings and finish conditions (useful in fixed-step tests). */
	void EvaluateRaceProgress(double WorldTimeSeconds);

protected:
	/** Configured race distance in laps (overridable via ?Laps=N map option). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|Race", meta = (ClampMin = "1"))
	int32 TotalRaceLaps = 3;

	/** Automatically begin the start lights countdown when StartPlay runs. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|Race")
	bool bAutoStartCountdown = true;

	/** Duration between lighting each of the 5 red start gantry lights (seconds). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|Race", meta = (ClampMin = "0.05"))
	float CountdownLightIntervalSeconds = 0.85f;

	/** Hold duration after all 5 lights are illuminated before Lights Out (seconds). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|Race", meta = (ClampMin = "0.0"))
	float LightsOutHoldDelaySeconds = 0.65f;

private:
	struct FNonPlayerFinishRecord
	{
		bool bFinished = false;
		double RawFinishTimeSeconds = 0.0;
	};

	AApexTrackManager* FindOrInitializeTrackManager() const;
	void SyncVehicleLaunchLocks(bool bLocked) const;
	void UpdateCountdown(float DeltaSeconds);
	void TransitionToRacing();

	int32 NextGridSlotIndex = 0;
	float CountdownElapsedSeconds = 0.0f;
	double RaceStartWorldTimeSeconds = 0.0;
	TMap<TWeakObjectPtr<APawn>, FNonPlayerFinishRecord> NonPlayerFinishRecords;
};
