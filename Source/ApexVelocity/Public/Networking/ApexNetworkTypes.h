#pragma once

#include "CoreMinimal.h"
#include "ApexNetworkTypes.generated.h"

/**
 * Lifecycle state for the Apex Velocity online session subsystem.
 */
UENUM(BlueprintType)
enum class EApexSessionState : uint8
{
	Idle         UMETA(DisplayName = "Idle"),
	Creating     UMETA(DisplayName = "Creating Session"),
	InLobby      UMETA(DisplayName = "In Lobby"),
	Searching    UMETA(DisplayName = "Searching Sessions"),
	Joining      UMETA(DisplayName = "Joining Session"),
	StartingRace UMETA(DisplayName = "Starting Race"),
	InRace       UMETA(DisplayName = "In Race"),
	Destroying   UMETA(DisplayName = "Destroying Session"),
	Error        UMETA(DisplayName = "Error")
};

/**
 * Network connectivity state replicated on AApexPlayerState.
 */
UENUM(BlueprintType)
enum class EApexConnectionStatus : uint8
{
	Connected    UMETA(DisplayName = "Connected"),
	Disconnected UMETA(DisplayName = "Disconnected"),
	Reconnecting UMETA(DisplayName = "Reconnecting")
};

/**
 * UI-friendly summary of a discovered OnlineSubsystem session.
 */
USTRUCT(BlueprintType)
struct APEXVELOCITY_API FApexSessionSearchEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	FString SessionName;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	FString HostName;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	FString MapName;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	int32 CurrentPlayers = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	int32 MaxPlayers = 20;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	int32 PingMs = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	int32 TotalLaps = 3;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	bool bIsLAN = true;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	int32 SearchResultIndex = INDEX_NONE;
};

/**
 * Replicated lobby roster entry displayed inside UApexMultiplayerLobbyWidget.
 */
USTRUCT(BlueprintType)
struct APEXVELOCITY_API FApexLobbyPlayerEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	int32 PlayerId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	FString PlayerName;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	bool bIsHost = false;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	bool bIsReady = false;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	int32 SelectedTeamIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	EApexConnectionStatus ConnectionStatus = EApexConnectionStatus::Connected;

	UPROPERTY(BlueprintReadOnly, Category = "Apex|Networking")
	float PingMs = 0.0f;
};
