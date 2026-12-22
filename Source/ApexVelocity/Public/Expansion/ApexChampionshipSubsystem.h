#pragma once

#include "CoreMinimal.h"
#include "Expansion/ApexExpansionTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ApexChampionshipSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnApexChampionshipUpdated);

/**
 * Manages 6-round FIA-scored World Championships and persistent-ready Career Mode progression
 * (driver tier, reputation XP, budget credits, contracts, and unlocked Formula car specs).
 */
UCLASS()
class APEXVELOCITY_API UApexChampionshipSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Initializes a fresh 6-round World Championship across all international-inspired circuits. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Championship")
	void StartChampionship(const FString& PlayerName, const TArray<FString>& AIDriverNames);

	/** Awards FIA points (25,18,15,12,10,8,6,4,2,1 + 1 Fastest Lap) for the current round and sorts standings. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Championship")
	void RecordRoundResult(const TArray<FString>& FinishingOrderNames, const FString& FastestLapDriverName);

	UFUNCTION(BlueprintCallable, Category = "Apex|Championship")
	bool AdvanceToNextRound();

	UFUNCTION(BlueprintPure, Category = "Apex|Championship")
	EApexCircuitId GetCurrentRoundCircuit() const;

	UFUNCTION(BlueprintPure, Category = "Apex|Championship")
	int32 GetCurrentRoundIndex() const { return CurrentRoundIndex; }

	UFUNCTION(BlueprintPure, Category = "Apex|Championship")
	int32 GetTotalRounds() const { return Calendar.Num(); }

	UFUNCTION(BlueprintPure, Category = "Apex|Championship")
	bool IsChampionshipFinished() const { return bChampionshipFinished; }

	UFUNCTION(BlueprintPure, Category = "Apex|Championship")
	const TArray<FApexChampionshipEntry>& GetChampionshipStandings() const { return Standings; }

	UFUNCTION(BlueprintPure, Category = "Apex|Championship")
	static int32 GetFIAPointsForPosition(int32 Position1Based);

	// --- Career Mode ---
	UFUNCTION(BlueprintCallable, Category = "Apex|Career")
	void StartCareer(const FString& DriverName);

	UFUNCTION(BlueprintCallable, Category = "Apex|Career")
	void RecordCareerRaceFinish(int32 FinishPosition1Based, bool bFastestLap);

	UFUNCTION(BlueprintPure, Category = "Apex|Career")
	const FApexCareerProfile& GetCareerProfile() const { return CareerProfile; }

	UFUNCTION(BlueprintPure, Category = "Apex|Career")
	bool IsCarSpecUnlocked(EApexCarSpecId SpecId) const;

	UPROPERTY(BlueprintAssignable, Category = "Apex|Championship")
	FOnApexChampionshipUpdated OnChampionshipUpdated;

private:
	void UpdateCareerTierAndUnlocks();

	TArray<EApexCircuitId> Calendar;
	TArray<FApexChampionshipEntry> Standings;
	int32 CurrentRoundIndex = 0;
	bool bChampionshipFinished = false;
	FApexCareerProfile CareerProfile;
};
