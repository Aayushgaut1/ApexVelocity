#pragma once

#include "CoreMinimal.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Networking/ApexNetworkTypes.h"
#include "OnlineSessionSettings.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ApexSessionSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnApexSessionStateChanged, EApexSessionState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnApexSessionSearchComplete, const TArray<FApexSessionSearchEntry>&, Results);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnApexSessionError, const FString&, ErrorMessage);

/**
 * OnlineSubsystem-backed session manager for Apex Velocity multiplayer.
 * Supports LAN & OnlineSubsystem sessions, server browser discovery, direct IP
 * dedicated-server joining, seamless listen-server race travel, and clean teardown.
 */
UCLASS()
class APEXVELOCITY_API UApexSessionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Creates and advertises a multiplayer racing session (listen server travel optional). */
	UFUNCTION(BlueprintCallable, Category = "Apex|Networking")
	bool HostRaceSession(
		const FString& SessionDisplayName = TEXT("Apex Velocity Grand Prix"),
		const FString& MapPath = TEXT("/Game/ApexVelocity/Maps/L_TestCircuit"),
		int32 MaxPlayers = 8,
		int32 TotalLaps = 3,
		int32 AICount = 4,
		bool bIsLAN = true,
		bool bTravelToMap = true);

	/** Searches for active LAN or online racing sessions. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Networking")
	bool FindRaceSessions(bool bSearchLAN = true, int32 MaxResults = 25);

	/** Joins a previously discovered session by its index in LastSearchEntries. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Networking")
	bool JoinRaceSessionByIndex(int32 ResultIndex);

	/** Connects directly to a dedicated or listen server address (e.g., "127.0.0.1:7777"). */
	UFUNCTION(BlueprintCallable, Category = "Apex|Networking")
	bool JoinServerByAddress(const FString& ServerAddress);

	/** Server-only seamless travel from lobby into the active race map. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Networking")
	bool StartMultiplayerRace(const FString& MapPath = TEXT("/Game/ApexVelocity/Maps/L_TestCircuit"), int32 TotalLaps = 3, int32 AICount = 4);

	/** Leaves and destroys the current online session. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Networking")
	bool DestroyCurrentSession();

	UFUNCTION(BlueprintPure, Category = "Apex|Networking")
	EApexSessionState GetSessionState() const { return SessionState; }

	UFUNCTION(BlueprintPure, Category = "Apex|Networking")
	bool HasActiveSession() const;

	UFUNCTION(BlueprintPure, Category = "Apex|Networking")
	const FString& GetActiveSessionDisplayName() const { return ActiveSessionDisplayName; }

	UFUNCTION(BlueprintPure, Category = "Apex|Networking")
	const TArray<FApexSessionSearchEntry>& GetLastSearchResults() const { return LastSearchEntries; }

	UFUNCTION(BlueprintPure, Category = "Apex|Networking")
	const FString& GetLastErrorMessage() const { return LastErrorMessage; }

	UFUNCTION(BlueprintPure, Category = "Apex|Networking")
	FString GetActiveOnlineSubsystemName() const;

	UPROPERTY(BlueprintAssignable, Category = "Apex|Networking")
	FOnApexSessionStateChanged OnSessionStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Apex|Networking")
	FOnApexSessionSearchComplete OnSessionSearchComplete;

	UPROPERTY(BlueprintAssignable, Category = "Apex|Networking")
	FOnApexSessionError OnSessionError;

	/** Shared OnlineSubsystem session key names. */
	static const FName SessionNameKey;
	static const FName SettingDisplayNameKey;
	static const FName SettingMapNameKey;
	static const FName SettingTotalLapsKey;
	static const FName SettingAICountKey;

private:
	IOnlineSessionPtr GetSessionInterface() const;
	void SetSessionState(EApexSessionState NewState);
	void EmitError(const FString& Message);
	void ClearBoundDelegates();

	void HandleCreateSessionComplete(FName SessionName, bool bWasSuccessful);
	void HandleFindSessionsComplete(bool bWasSuccessful);
	void HandleJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
	void HandleDestroySessionComplete(FName SessionName, bool bWasSuccessful);

	EApexSessionState SessionState = EApexSessionState::Idle;
	FString ActiveSessionDisplayName;
	FString PendingMapPath;
	int32 PendingTotalLaps = 3;
	int32 PendingAICount = 4;
	bool bPendingTravelToMap = false;
	FString LastErrorMessage;

	TSharedPtr<FOnlineSessionSearch> LastSessionSearch;
	TArray<FApexSessionSearchEntry> LastSearchEntries;

	FDelegateHandle CreateSessionCompleteHandle;
	FDelegateHandle FindSessionsCompleteHandle;
	FDelegateHandle JoinSessionCompleteHandle;
	FDelegateHandle DestroySessionCompleteHandle;
};
