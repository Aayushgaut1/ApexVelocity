#pragma once

#include "CoreMinimal.h"
#include "Graphics/ApexGraphicsTypes.h"
#include "ApexExpansionTypes.generated.h"

/**
 * Six Formula racing circuits inspired by iconic international motorsport venues.
 */
UENUM(BlueprintType)
enum class EApexCircuitId : uint8
{
	Silverhurst      UMETA(DisplayName = "Silverhurst Grand Prix (UK)"),
	MonteRiviera     UMETA(DisplayName = "Monte Riviera Street (MC)"),
	MonzaAutodromo   UMETA(DisplayName = "Monza Autodromo (IT)"),
	ArdennesSpa      UMETA(DisplayName = "Ardennes Forest Circuit (BE)"),
	SuzukaFigure     UMETA(DisplayName = "Suzuka Figure-S (JP)"),
	YasMarinaHarbour UMETA(DisplayName = "Yas Harbour Twilight (AE)")
};

/**
 * Selectable Formula car aerodynamic & powertrain spec packages.
 */
UENUM(BlueprintType)
enum class EApexCarSpecId : uint8
{
	ApexV6Standard      UMETA(DisplayName = "Apex V6 Standard"),
	ApexV6LowDrag       UMETA(DisplayName = "Apex V6 Low-Drag (Temple)"),
	ApexV6HighDownforce UMETA(DisplayName = "Apex V6 High-Downforce (Street)"),
	ApexV6LightHybrid   UMETA(DisplayName = "Apex V6 Lightweight Hybrid"),
	ApexV6Endurance     UMETA(DisplayName = "Apex V6 Endurance")
};

/**
 * Pirelli-inspired racing tire compounds affecting grip, thermal window, wear, and wet performance.
 */
UENUM(BlueprintType)
enum class EApexTireCompound : uint8
{
	Soft   UMETA(DisplayName = "Soft (C5 Red)"),
	Medium UMETA(DisplayName = "Medium (C3 Yellow)"),
	Hard   UMETA(DisplayName = "Hard (C1 White)"),
	Wet    UMETA(DisplayName = "Full Wet (Blue)")
};

/**
 * Career progression tier unlocked by championship results and reputation.
 */
UENUM(BlueprintType)
enum class EApexCareerTier : uint8
{
	Rookie      UMETA(DisplayName = "Rookie"),
	Midfield    UMETA(DisplayName = "Midfield Contender"),
	FrontRunner UMETA(DisplayName = "Front Runner"),
	Champion    UMETA(DisplayName = "World Champion")
};

/**
 * Metadata and closed-loop control points defining an international circuit layout.
 */
USTRUCT(BlueprintType)
struct APEXVELOCITY_API FApexCircuitDefinition
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Circuit")
	EApexCircuitId CircuitId = EApexCircuitId::Silverhurst;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Circuit")
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Circuit")
	FString CountryCode;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Circuit")
	FString Description;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Circuit")
	int32 DefaultLaps = 3;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Circuit")
	EApexWeatherCondition RecommendedWeather = EApexWeatherCondition::Clear;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Circuit")
	float DefaultTrackTempC = 32.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Circuit")
	float PitEntryFraction = 0.88f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Circuit")
	float PitExitFraction = 0.08f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Circuit")
	TArray<FVector> ControlPoints;
};

/**
 * Performance & livery definition for a selectable Formula car specification.
 */
USTRUCT(BlueprintType)
struct APEXVELOCITY_API FApexCarSpecDefinition
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Car")
	EApexCarSpecId SpecId = EApexCarSpecId::ApexV6Standard;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Car")
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Car")
	FString Description;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Car")
	float ChassisMassKg = 798.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Car")
	float PeakTorqueNm = 1150.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Car")
	float BaseDragCoefficient = 0.78f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Car")
	float DRSDragCoefficient = 0.54f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Car")
	float BaseDownforceCoefficient = 2.65f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Car")
	float DRSDownforceCoefficient = 2.05f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Car")
	float TireWearMultiplier = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Car")
	int32 DefaultTeamLiveryIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Car")
	int32 RequiredReputation = 0;
};

/**
 * Single driver row in the World Championship standings table.
 */
USTRUCT(BlueprintType)
struct APEXVELOCITY_API FApexChampionshipEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Championship")
	FString DriverName;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Championship")
	int32 TeamLiveryIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Championship")
	int32 Points = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Championship")
	int32 Wins = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Championship")
	int32 Podiums = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Championship")
	int32 FastestLaps = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Championship")
	int32 RacesCompleted = 0;
};

/**
 * Persistent-ready player career mode profile.
 */
USTRUCT(BlueprintType)
struct APEXVELOCITY_API FApexCareerProfile
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Career")
	FString DriverName = TEXT("Apex Rookie");

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Career")
	int32 SeasonNumber = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Career")
	EApexCareerTier Tier = EApexCareerTier::Rookie;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Career")
	int32 ReputationXP = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Career")
	int32 TeamBudgetCredits = 100000;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Career")
	int32 CareerWins = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Career")
	int32 CareerPodiums = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Career")
	int32 ContractTargetPosition = 5;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Career")
	int32 ContractsCompleted = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Career")
	TArray<EApexCarSpecId> UnlockedCarSpecs;
};
