#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AI/ApexAITypes.h"
#include "Expansion/ApexExpansionTypes.h"
#include "Graphics/ApexGraphicsTypes.h"
#include "Racing/ApexRaceTypes.h"
#include "ApexGameModeBase.generated.h"

class AApexAIController;
class AApexFormulaVehicle;
class AApexTrackManager;

/**
 * Authoritative game mode for Apex Velocity sessions.
 * Drives starting grid spawns (player + AI opponents), lights-out countdown,
 * live standings, configurable lap counts, finish classification, and race restarts.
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
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

	/** Leaves lobby wait mode, syncs team liveries, spawns AI fillers, and begins countdown. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Multiplayer")
	void StartRaceFromLobby();

	/** Registers a newly joined human player into the lobby/grid roster. */
	void RegisterHumanPlayer(APlayerController* NewPlayer);

	/** Marks a leaving player disconnected, promotes host if needed, and re-evaluates finish conditions. */
	void HandlePlayerDisconnect(AController* Exiting);

	/** Refreshes replicated lobby roster on AApexGameStateBase. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Multiplayer")
	void RefreshLobbyRoster();

	UFUNCTION(BlueprintPure, Category = "Apex|Multiplayer")
	bool IsLobbyModeActive() const { return bStartInLobbyMode; }

	UFUNCTION(BlueprintPure, Category = "Apex|Multiplayer")
	int32 GetMaxPlayers() const { return MaxPlayers; }

	/** Sets the target number of laps for the race (>= 1) and syncs GameState. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Race")
	void SetTotalRaceLaps(int32 NewTotalRaceLaps);

	UFUNCTION(BlueprintPure, Category = "Apex|Race")
	int32 GetTotalRaceLaps() const { return TotalRaceLaps; }

	/** Configures number of AI Formula opponents to spawn on the grid. */
	UFUNCTION(BlueprintCallable, Category = "Apex|AI")
	void SetAIOpponentCount(int32 NewAICount);

	UFUNCTION(BlueprintPure, Category = "Apex|AI")
	int32 GetAIOpponentCount() const { return AIOpponentCount; }

	/** Configures skill tier applied to spawned AI opponents. */
	UFUNCTION(BlueprintCallable, Category = "Apex|AI")
	void SetAIDifficulty(EApexAIDifficulty NewDifficulty);

	UFUNCTION(BlueprintPure, Category = "Apex|AI")
	EApexAIDifficulty GetAIDifficulty() const { return AIDifficulty; }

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

	/** Spawns configured AI opponents onto staggered grid slots behind/beside players. */
	UFUNCTION(BlueprintCallable, Category = "Apex|AI")
	void SpawnAIOpponents();

protected:
	/** Configured race distance in laps (overridable via ?Laps=N map option). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|Race", meta = (ClampMin = "1"))
	int32 TotalRaceLaps = 3;

	/** Number of AI opponent drivers spawned when a circuit is active (overridable via ?AI=N). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|AI", meta = (ClampMin = "0", ClampMax = "19"))
	int32 AIOpponentCount = 3;

	/** Default difficulty tier for spawned AI opponents. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|AI")
	EApexAIDifficulty AIDifficulty = EApexAIDifficulty::Pro;

	/** Initial weather preset (overridable via ?Weather=Clear|Overcast|LightRain|HeavyRain). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|Weather")
	EApexWeatherCondition InitialWeatherCondition = EApexWeatherCondition::Clear;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|AI")
	TSubclassOf<AApexAIController> AIControllerClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|AI")
	TSubclassOf<AApexFormulaVehicle> AIVehicleClass;

	/** Automatically begin the start lights countdown when StartPlay runs. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|Race")
	bool bAutoStartCountdown = true;

	/** Duration between lighting each of the 5 red start gantry lights (seconds). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|Race", meta = (ClampMin = "0.05"))
	float CountdownLightIntervalSeconds = 0.85f;

	/** Hold duration after all 5 lights are illuminated before Lights Out (seconds). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|Race", meta = (ClampMin = "0.0"))
	float LightsOutHoldDelaySeconds = 0.65f;

	/** When true (?Lobby=1), holds race countdown until host invokes StartRaceFromLobby(). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|Multiplayer")
	bool bStartInLobbyMode = false;

	/** Maximum human players allowed in session (?MaxPlayers=N). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|Multiplayer", meta = (ClampMin = "2", ClampMax = "20"))
	int32 MaxPlayers = 8;

	/** Session display name (?SessionName=...). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|Multiplayer")
	FString SessionDisplayName = TEXT("Apex Velocity Grand Prix");

	/** Optional circuit layout override (?Circuit=Silverhurst|MonteRiviera|MonzaAutodromo|ArdennesSpa|SuzukaFigure|YasMarinaHarbour). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|Expansion")
	EApexCircuitId SelectedCircuitId = EApexCircuitId::Silverhurst;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|Expansion")
	bool bOverrideCircuitLayout = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Apex|Expansion")
	bool bDynamicWeatherCycle = false;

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
	void SpawnGantryStartLights();
	void SyncGantryStartLights(int32 LitCount, bool bLightsOut);

	int32 NextGridSlotIndex = 0;
	int32 NextLobbyTeamIndex = 0;
	float CountdownElapsedSeconds = 0.0f;
	int32 LastSyncedGantryLights = -1;
	bool bLastSyncedLightsOut = false;
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UMaterialInstanceDynamic>> GantryLightMIDs;
	TArray<TWeakObjectPtr<class AApexPlayerState>> RegisteredHumanPlayers;
	double RaceStartWorldTimeSeconds = 0.0;
	bool bAISpawnedForSession = false;
	FString PendingVerificationScreenshotPath;
	bool bVerificationScreenshotTaken = false;
	TMap<TWeakObjectPtr<APawn>, FNonPlayerFinishRecord> NonPlayerFinishRecords;
};
