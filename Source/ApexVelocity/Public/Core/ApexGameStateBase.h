#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Racing/ApexRaceTypes.h"
#include "ApexGameStateBase.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnApexRacePhaseChanged, EApexRacePhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnApexCountdownLightsChanged, int32, LightsLit);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnApexStandingsUpdated);

/**
 * Replicated session state for Apex Velocity.
 * Hosts authoritative race phase, countdown start lights, lap count, and sorted driver standings.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API AApexGameStateBase : public AGameStateBase
{
	GENERATED_BODY()

public:
	AApexGameStateBase();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void SetRacePhase(EApexRacePhase NewPhase);
	void SetTotalRaceLaps(int32 InTotalRaceLaps);
	void SetCountdownLightsState(int32 InLightsLit, bool bInLightsOut);
	void SetRaceTiming(double InRaceStartWorldTimeSeconds, double InRaceElapsedTimeSeconds);
	void SetStandings(const TArray<FApexDriverStanding>& InStandings);

	UFUNCTION(BlueprintPure, Category = "Apex|Racing")
	EApexRacePhase GetRacePhase() const { return RacePhase; }

	UFUNCTION(BlueprintPure, Category = "Apex|Racing")
	bool IsRaceStartLocked() const { return RacePhase == EApexRacePhase::WaitingToStart || RacePhase == EApexRacePhase::Countdown; }

	UFUNCTION(BlueprintPure, Category = "Apex|Racing")
	int32 GetTotalRaceLaps() const { return TotalRaceLaps; }

	UFUNCTION(BlueprintPure, Category = "Apex|Racing")
	int32 GetCountdownLightsLit() const { return CountdownLightsLit; }

	UFUNCTION(BlueprintPure, Category = "Apex|Racing")
	bool AreLightsOut() const { return bLightsOut; }

	UFUNCTION(BlueprintPure, Category = "Apex|Racing")
	double GetRaceElapsedTimeSeconds() const { return RaceElapsedTimeSeconds; }

	UFUNCTION(BlueprintPure, Category = "Apex|Racing")
	const TArray<FApexDriverStanding>& GetStandings() const { return Standings; }

	UFUNCTION(BlueprintPure, Category = "Apex|Racing")
	bool GetStandingForPlayer(const APlayerState* TargetPlayerState, FApexDriverStanding& OutStanding) const;

	UPROPERTY(BlueprintAssignable, Category = "Apex|Racing")
	FOnApexRacePhaseChanged OnRacePhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Apex|Racing")
	FOnApexCountdownLightsChanged OnCountdownLightsChanged;

	UPROPERTY(BlueprintAssignable, Category = "Apex|Racing")
	FOnApexStandingsUpdated OnStandingsUpdated;

protected:
	UFUNCTION()
	void OnRep_RacePhase();

	UFUNCTION()
	void OnRep_CountdownLights();

	UFUNCTION()
	void OnRep_Standings();

	UPROPERTY(ReplicatedUsing = OnRep_RacePhase, BlueprintReadOnly, Category = "Apex|Racing")
	EApexRacePhase RacePhase = EApexRacePhase::WaitingToStart;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Racing")
	int32 TotalRaceLaps = 3;

	UPROPERTY(ReplicatedUsing = OnRep_CountdownLights, BlueprintReadOnly, Category = "Apex|Racing")
	int32 CountdownLightsLit = 0;

	UPROPERTY(ReplicatedUsing = OnRep_CountdownLights, BlueprintReadOnly, Category = "Apex|Racing")
	bool bLightsOut = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Racing")
	double RaceStartWorldTimeSeconds = 0.0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Apex|Racing")
	double RaceElapsedTimeSeconds = 0.0;

	UPROPERTY(ReplicatedUsing = OnRep_Standings, BlueprintReadOnly, Category = "Apex|Racing")
	TArray<FApexDriverStanding> Standings;
};
