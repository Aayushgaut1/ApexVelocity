#include "Core/ApexPlayerState.h"
#include "Net/UnrealNetwork.h"

AApexPlayerState::AApexPlayerState()
{
}

void AApexPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AApexPlayerState, CurrentLap);
	DOREPLIFETIME(AApexPlayerState, CompletedLaps);
	DOREPLIFETIME(AApexPlayerState, LastLapTimeSeconds);
	DOREPLIFETIME(AApexPlayerState, BestLapTimeSeconds);
	DOREPLIFETIME(AApexPlayerState, NextCheckpointIndex);
	DOREPLIFETIME(AApexPlayerState, bCurrentLapValid);
	DOREPLIFETIME(AApexPlayerState, RacePosition);
	DOREPLIFETIME(AApexPlayerState, TrackLimitWarnings);
	DOREPLIFETIME(AApexPlayerState, TotalPenaltySeconds);
	DOREPLIFETIME(AApexPlayerState, bHasFinishedRace);
	DOREPLIFETIME(AApexPlayerState, FinishRaceTimeSeconds);
	DOREPLIFETIME(AApexPlayerState, EffectiveFinishTimeSeconds);
	DOREPLIFETIME(AApexPlayerState, PenaltyHistory);
	DOREPLIFETIME(AApexPlayerState, bIsLobbyReady);
	DOREPLIFETIME(AApexPlayerState, bIsSessionHost);
	DOREPLIFETIME(AApexPlayerState, SelectedTeamIndex);
	DOREPLIFETIME(AApexPlayerState, ConnectionStatus);
}

void AApexPlayerState::UpdateLapTimingSummary(
	int32 InCurrentLap,
	int32 InCompletedLaps,
	double InLastLapTime,
	double InBestLapTime,
	int32 InNextCheckpoint,
	bool bInCurrentLapValid)
{
	CurrentLap = InCurrentLap;
	CompletedLaps = InCompletedLaps;
	LastLapTimeSeconds = InLastLapTime;
	BestLapTimeSeconds = InBestLapTime;
	NextCheckpointIndex = InNextCheckpoint;
	bCurrentLapValid = bInCurrentLapValid;
}

void AApexPlayerState::SetRacePosition(int32 InPosition)
{
	RacePosition = FMath::Max(1, InPosition);
}

void AApexPlayerState::RecordTrackLimitInfraction(
	int32 NewWarningCount,
	float AddedPenaltySeconds,
	int32 LapNumber,
	const FString& Reason)
{
	TrackLimitWarnings = FMath::Max(TrackLimitWarnings, NewWarningCount);
	TotalPenaltySeconds += FMath::Max(0.0f, AddedPenaltySeconds);

	FApexPenaltyRecord Record;
	Record.PenaltyType = AddedPenaltySeconds > 0.0f ? EApexPenaltyType::TimePenalty : EApexPenaltyType::Warning;
	Record.TimePenaltySeconds = FMath::Max(0.0f, AddedPenaltySeconds);
	Record.LapNumber = LapNumber;
	Record.Reason = Reason;
	PenaltyHistory.Add(Record);

	if (bHasFinishedRace)
	{
		EffectiveFinishTimeSeconds = FinishRaceTimeSeconds + static_cast<double>(TotalPenaltySeconds);
	}

	OnRep_StewardState();
}

void AApexPlayerState::ApplyTimePenalty(float Seconds, EApexPenaltyType PenaltyType, int32 LapNumber, const FString& Reason)
{
	const float ClampedSeconds = FMath::Max(0.0f, Seconds);
	TotalPenaltySeconds += ClampedSeconds;

	FApexPenaltyRecord Record;
	Record.PenaltyType = PenaltyType;
	Record.TimePenaltySeconds = ClampedSeconds;
	Record.LapNumber = LapNumber;
	Record.Reason = Reason;
	PenaltyHistory.Add(Record);

	if (bHasFinishedRace)
	{
		EffectiveFinishTimeSeconds = FinishRaceTimeSeconds + static_cast<double>(TotalPenaltySeconds);
	}

	OnRep_StewardState();
}

void AApexPlayerState::MarkRaceFinished(double RawFinishTimeSeconds)
{
	if (bHasFinishedRace)
	{
		return;
	}

	bHasFinishedRace = true;
	FinishRaceTimeSeconds = FMath::Max(0.0, RawFinishTimeSeconds);
	EffectiveFinishTimeSeconds = FinishRaceTimeSeconds + static_cast<double>(TotalPenaltySeconds);
}

void AApexPlayerState::ResetRaceStats()
{
	CurrentLap = 0;
	CompletedLaps = 0;
	LastLapTimeSeconds = 0.0;
	BestLapTimeSeconds = 0.0;
	NextCheckpointIndex = 0;
	bCurrentLapValid = true;
	RacePosition = 1;
	TrackLimitWarnings = 0;
	TotalPenaltySeconds = 0.0f;
	bHasFinishedRace = false;
	FinishRaceTimeSeconds = 0.0;
	EffectiveFinishTimeSeconds = 0.0;
	PenaltyHistory.Reset();
}

void AApexPlayerState::SetLobbyReady(bool bReady)
{
	if (bIsLobbyReady != bReady)
	{
		bIsLobbyReady = bReady;
		OnRep_LobbyState();
	}
}

void AApexPlayerState::SetSessionHost(bool bHost)
{
	if (bIsSessionHost != bHost)
	{
		bIsSessionHost = bHost;
		OnRep_LobbyState();
	}
}

void AApexPlayerState::SetSelectedTeamIndex(int32 NewTeamIndex)
{
	const int32 Normalized = FMath::Abs(NewTeamIndex) % 10;
	if (SelectedTeamIndex != Normalized)
	{
		SelectedTeamIndex = Normalized;
		OnRep_LobbyState();
	}
}

void AApexPlayerState::SetConnectionStatus(EApexConnectionStatus NewStatus)
{
	if (ConnectionStatus != NewStatus)
	{
		ConnectionStatus = NewStatus;
		OnRep_LobbyState();
	}
}

void AApexPlayerState::OnRep_StewardState()
{
	if (PenaltyHistory.Num() > 0)
	{
		OnStewardAlert.Broadcast(PenaltyHistory.Last(), TrackLimitWarnings);
	}
}

void AApexPlayerState::OnRep_LobbyState()
{
	OnLobbyStateChanged.Broadcast();
}
