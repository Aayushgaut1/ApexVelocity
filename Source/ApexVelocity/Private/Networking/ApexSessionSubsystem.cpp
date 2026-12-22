#include "Networking/ApexSessionSubsystem.h"
#include "ApexVelocity.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Online/OnlineSessionNames.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"

const FName UApexSessionSubsystem::SessionNameKey(NAME_GameSession);
const FName UApexSessionSubsystem::SettingDisplayNameKey(TEXT("APEX_SESSION_NAME"));
const FName UApexSessionSubsystem::SettingMapNameKey(TEXT("APEX_MAP_NAME"));
const FName UApexSessionSubsystem::SettingTotalLapsKey(TEXT("APEX_TOTAL_LAPS"));
const FName UApexSessionSubsystem::SettingAICountKey(TEXT("APEX_AI_COUNT"));

void UApexSessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	SessionState = EApexSessionState::Idle;
	UE_LOG(LogApexVelocity, Log, TEXT("ApexSessionSubsystem initialized (OSS=%s)."), *GetActiveOnlineSubsystemName());
}

void UApexSessionSubsystem::Deinitialize()
{
	ClearBoundDelegates();
	Super::Deinitialize();
}

IOnlineSessionPtr UApexSessionSubsystem::GetSessionInterface() const
{
	if (const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr)
	{
		return Online::GetSessionInterface(World);
	}
	if (IOnlineSubsystem* OSS = IOnlineSubsystem::Get())
	{
		return OSS->GetSessionInterface();
	}
	return nullptr;
}

FString UApexSessionSubsystem::GetActiveOnlineSubsystemName() const
{
	if (const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr)
	{
		if (IOnlineSubsystem* OSS = Online::GetSubsystem(World))
		{
			return OSS->GetSubsystemName().ToString();
		}
	}
	if (IOnlineSubsystem* OSS = IOnlineSubsystem::Get())
	{
		return OSS->GetSubsystemName().ToString();
	}
	return TEXT("None");
}

bool UApexSessionSubsystem::HasActiveSession() const
{
	if (const IOnlineSessionPtr Sessions = GetSessionInterface())
	{
		return Sessions->GetNamedSession(SessionNameKey) != nullptr;
	}
	return false;
}

void UApexSessionSubsystem::SetSessionState(EApexSessionState NewState)
{
	if (SessionState != NewState)
	{
		SessionState = NewState;
		OnSessionStateChanged.Broadcast(SessionState);
	}
}

void UApexSessionSubsystem::EmitError(const FString& Message)
{
	LastErrorMessage = Message;
	SetSessionState(EApexSessionState::Error);
	UE_LOG(LogApexVelocity, Warning, TEXT("ApexSessionSubsystem Error: %s"), *Message);
	OnSessionError.Broadcast(Message);
}

void UApexSessionSubsystem::ClearBoundDelegates()
{
	if (const IOnlineSessionPtr Sessions = GetSessionInterface())
	{
		if (CreateSessionCompleteHandle.IsValid())
		{
			Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteHandle);
			CreateSessionCompleteHandle.Reset();
		}
		if (FindSessionsCompleteHandle.IsValid())
		{
			Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteHandle);
			FindSessionsCompleteHandle.Reset();
		}
		if (JoinSessionCompleteHandle.IsValid())
		{
			Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteHandle);
			JoinSessionCompleteHandle.Reset();
		}
		if (DestroySessionCompleteHandle.IsValid())
		{
			Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionCompleteHandle);
			DestroySessionCompleteHandle.Reset();
		}
	}
}

bool UApexSessionSubsystem::HostRaceSession(
	const FString& SessionDisplayName,
	const FString& MapPath,
	int32 MaxPlayers,
	int32 TotalLaps,
	int32 AICount,
	bool bIsLAN,
	bool bTravelToMap)
{
	IOnlineSessionPtr Sessions = GetSessionInterface();
	if (!Sessions.IsValid())
	{
		EmitError(TEXT("Online session interface unavailable."));
		return false;
	}

	if (Sessions->GetNamedSession(SessionNameKey) != nullptr)
	{
		DestroyCurrentSession();
	}

	ActiveSessionDisplayName = SessionDisplayName.IsEmpty() ? TEXT("Apex Velocity Grand Prix") : SessionDisplayName;
	PendingMapPath = MapPath.IsEmpty() ? TEXT("/Game/ApexVelocity/Maps/L_TestCircuit") : MapPath;
	PendingTotalLaps = FMath::Max(1, TotalLaps);
	PendingAICount = FMath::Clamp(AICount, 0, 19);
	bPendingTravelToMap = bTravelToMap;
	LastErrorMessage.Reset();

	FOnlineSessionSettings Settings;
	Settings.NumPublicConnections = FMath::Clamp(MaxPlayers, 2, 20);
	Settings.NumPrivateConnections = 0;
	Settings.bIsLANMatch = bIsLAN;
	Settings.bShouldAdvertise = true;
	Settings.bAllowJoinInProgress = true;
	Settings.bAllowInvites = true;
	Settings.bUsesPresence = !bIsLAN;
	Settings.bUseLobbiesIfAvailable = !bIsLAN;

	Settings.Set(SettingDisplayNameKey, ActiveSessionDisplayName, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	Settings.Set(SettingMapNameKey, PendingMapPath, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	Settings.Set(SettingTotalLapsKey, PendingTotalLaps, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	Settings.Set(SettingAICountKey, PendingAICount, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);

	if (CreateSessionCompleteHandle.IsValid())
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteHandle);
	}
	CreateSessionCompleteHandle = Sessions->AddOnCreateSessionCompleteDelegate_Handle(
		FOnCreateSessionCompleteDelegate::CreateUObject(this, &UApexSessionSubsystem::HandleCreateSessionComplete));

	SetSessionState(EApexSessionState::Creating);

	const UGameInstance* GI = GetGameInstance();
	const int32 HostingControllerId = 0;
	const bool bStarted = GI && Sessions->CreateSession(HostingControllerId, SessionNameKey, Settings);
	if (!bStarted)
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteHandle);
		CreateSessionCompleteHandle.Reset();
		EmitError(TEXT("Failed to start session creation."));
		return false;
	}

	return true;
}

void UApexSessionSubsystem::HandleCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	if (IOnlineSessionPtr Sessions = GetSessionInterface())
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteHandle);
		CreateSessionCompleteHandle.Reset();
	}

	if (!bWasSuccessful)
	{
		EmitError(FString::Printf(TEXT("Failed to create session '%s'."), *SessionName.ToString()));
		return;
	}

	SetSessionState(EApexSessionState::InLobby);
	UE_LOG(LogApexVelocity, Log, TEXT("Created session '%s' (Display='%s', Map='%s', Laps=%d, AI=%d)."),
		*SessionName.ToString(), *ActiveSessionDisplayName, *PendingMapPath, PendingTotalLaps, PendingAICount);

	if (bPendingTravelToMap)
	{
		if (UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr)
		{
			const FString TravelURL = FString::Printf(
				TEXT("%s?listen?Lobby=1?Laps=%d?AI=%d?SessionName=%s"),
				*PendingMapPath,
				PendingTotalLaps,
				PendingAICount,
				*ActiveSessionDisplayName.Replace(TEXT(" "), TEXT("_")));
			World->ServerTravel(TravelURL);
		}
	}
}

bool UApexSessionSubsystem::FindRaceSessions(bool bSearchLAN, int32 MaxResults)
{
	IOnlineSessionPtr Sessions = GetSessionInterface();
	if (!Sessions.IsValid())
	{
		EmitError(TEXT("Online session interface unavailable."));
		return false;
	}

	LastSearchEntries.Reset();
	LastSessionSearch = MakeShareable(new FOnlineSessionSearch());
	LastSessionSearch->MaxSearchResults = FMath::Clamp(MaxResults, 1, 100);
	LastSessionSearch->bIsLanQuery = bSearchLAN;
	LastSessionSearch->TimeoutInSeconds = 5.0f;

	if (FindSessionsCompleteHandle.IsValid())
	{
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteHandle);
	}
	FindSessionsCompleteHandle = Sessions->AddOnFindSessionsCompleteDelegate_Handle(
		FOnFindSessionsCompleteDelegate::CreateUObject(this, &UApexSessionSubsystem::HandleFindSessionsComplete));

	SetSessionState(EApexSessionState::Searching);

	const bool bStarted = Sessions->FindSessions(0, LastSessionSearch.ToSharedRef());
	if (!bStarted)
	{
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteHandle);
		FindSessionsCompleteHandle.Reset();
		EmitError(TEXT("Failed to initiate session search."));
		return false;
	}

	return true;
}

void UApexSessionSubsystem::HandleFindSessionsComplete(bool bWasSuccessful)
{
	if (IOnlineSessionPtr Sessions = GetSessionInterface())
	{
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteHandle);
		FindSessionsCompleteHandle.Reset();
	}

	LastSearchEntries.Reset();
	if (bWasSuccessful && LastSessionSearch.IsValid())
	{
		for (int32 i = 0; i < LastSessionSearch->SearchResults.Num(); ++i)
		{
			const FOnlineSessionSearchResult& SR = LastSessionSearch->SearchResults[i];
			FApexSessionSearchEntry Entry;
			Entry.SearchResultIndex = i;
			Entry.HostName = SR.Session.OwningUserName;
			Entry.MaxPlayers = SR.Session.SessionSettings.NumPublicConnections;
			Entry.CurrentPlayers = FMath::Max(0, Entry.MaxPlayers - SR.Session.NumOpenPublicConnections);
			Entry.PingMs = SR.PingInMs;
			Entry.bIsLAN = SR.Session.SessionSettings.bIsLANMatch;
			SR.Session.SessionSettings.Get(SettingDisplayNameKey, Entry.SessionName);
			SR.Session.SessionSettings.Get(SettingMapNameKey, Entry.MapName);
			SR.Session.SessionSettings.Get(SettingTotalLapsKey, Entry.TotalLaps);
			if (Entry.SessionName.IsEmpty())
			{
				Entry.SessionName = Entry.HostName;
			}
			LastSearchEntries.Add(Entry);
		}
	}

	SetSessionState(HasActiveSession() ? EApexSessionState::InLobby : EApexSessionState::Idle);
	OnSessionSearchComplete.Broadcast(LastSearchEntries);
}

bool UApexSessionSubsystem::JoinRaceSessionByIndex(int32 ResultIndex)
{
	IOnlineSessionPtr Sessions = GetSessionInterface();
	if (!Sessions.IsValid() || !LastSessionSearch.IsValid() || !LastSessionSearch->SearchResults.IsValidIndex(ResultIndex))
	{
		EmitError(TEXT("Invalid session search result index."));
		return false;
	}

	if (JoinSessionCompleteHandle.IsValid())
	{
		Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteHandle);
	}
	JoinSessionCompleteHandle = Sessions->AddOnJoinSessionCompleteDelegate_Handle(
		FOnJoinSessionCompleteDelegate::CreateUObject(this, &UApexSessionSubsystem::HandleJoinSessionComplete));

	SetSessionState(EApexSessionState::Joining);
	if (!Sessions->JoinSession(0, SessionNameKey, LastSessionSearch->SearchResults[ResultIndex]))
	{
		Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteHandle);
		JoinSessionCompleteHandle.Reset();
		EmitError(TEXT("Failed to start JoinSession request."));
		return false;
	}
	return true;
}

void UApexSessionSubsystem::HandleJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	IOnlineSessionPtr Sessions = GetSessionInterface();
	if (Sessions.IsValid())
	{
		Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteHandle);
		JoinSessionCompleteHandle.Reset();
	}

	if (Result != EOnJoinSessionCompleteResult::Success || !Sessions.IsValid())
	{
		EmitError(FString::Printf(TEXT("JoinSession failed with result code %d."), static_cast<int32>(Result)));
		return;
	}

	FString ConnectString;
	if (!Sessions->GetResolvedConnectString(SessionName, ConnectString) || ConnectString.IsEmpty())
	{
		EmitError(TEXT("Could not resolve host connect address."));
		return;
	}

	SetSessionState(EApexSessionState::InLobby);
	JoinServerByAddress(ConnectString);
}

bool UApexSessionSubsystem::JoinServerByAddress(const FString& ServerAddress)
{
	const FString Trimmed = ServerAddress.TrimStartAndEnd();
	if (Trimmed.IsEmpty())
	{
		EmitError(TEXT("Server address cannot be empty."));
		return false;
	}

	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		EmitError(TEXT("No local PlayerController available for ClientTravel."));
		return false;
	}

	UE_LOG(LogApexVelocity, Log, TEXT("ClientTravel to server address: %s"), *Trimmed);
	SetSessionState(EApexSessionState::Joining);
	PC->ClientTravel(Trimmed, ETravelType::TRAVEL_Absolute);
	return true;
}

bool UApexSessionSubsystem::StartMultiplayerRace(const FString& MapPath, int32 TotalLaps, int32 AICount)
{
	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (!World || World->GetAuthGameMode() == nullptr)
	{
		EmitError(TEXT("Only the server/host can start a multiplayer race."));
		return false;
	}

	const FString TargetMap = MapPath.IsEmpty() ? TEXT("/Game/ApexVelocity/Maps/L_TestCircuit") : MapPath;
	const int32 ClampedLaps = FMath::Max(1, TotalLaps);
	const int32 ClampedAI = FMath::Clamp(AICount, 0, 19);

	SetSessionState(EApexSessionState::StartingRace);
	const FString TravelURL = FString::Printf(TEXT("%s?listen?Laps=%d?AI=%d"), *TargetMap, ClampedLaps, ClampedAI);
	UE_LOG(LogApexVelocity, Log, TEXT("Host starting multiplayer race via ServerTravel: %s"), *TravelURL);
	return World->ServerTravel(TravelURL);
}

bool UApexSessionSubsystem::DestroyCurrentSession()
{
	IOnlineSessionPtr Sessions = GetSessionInterface();
	if (!Sessions.IsValid() || Sessions->GetNamedSession(SessionNameKey) == nullptr)
	{
		ActiveSessionDisplayName.Reset();
		SetSessionState(EApexSessionState::Idle);
		return false;
	}

	if (DestroySessionCompleteHandle.IsValid())
	{
		Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionCompleteHandle);
	}
	DestroySessionCompleteHandle = Sessions->AddOnDestroySessionCompleteDelegate_Handle(
		FOnDestroySessionCompleteDelegate::CreateUObject(this, &UApexSessionSubsystem::HandleDestroySessionComplete));

	SetSessionState(EApexSessionState::Destroying);
	return Sessions->DestroySession(SessionNameKey);
}

void UApexSessionSubsystem::HandleDestroySessionComplete(FName SessionName, bool bWasSuccessful)
{
	if (IOnlineSessionPtr Sessions = GetSessionInterface())
	{
		Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionCompleteHandle);
		DestroySessionCompleteHandle.Reset();
	}

	ActiveSessionDisplayName.Reset();
	SetSessionState(bWasSuccessful ? EApexSessionState::Idle : EApexSessionState::Error);
	UE_LOG(LogApexVelocity, Log, TEXT("Destroyed session '%s' (Success=%d)."), *SessionName.ToString(), bWasSuccessful ? 1 : 0);
}
