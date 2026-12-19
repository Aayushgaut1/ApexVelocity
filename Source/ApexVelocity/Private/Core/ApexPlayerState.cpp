#include "Core/ApexPlayerState.h"
#include "Net/UnrealNetwork.h"

AApexPlayerState::AApexPlayerState()
{
}

void AApexPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AApexPlayerState, CurrentLap);
	DOREPLIFETIME(AApexPlayerState, LastLapTimeSeconds);
	DOREPLIFETIME(AApexPlayerState, BestLapTimeSeconds);
	DOREPLIFETIME(AApexPlayerState, NextCheckpointIndex);
}

void AApexPlayerState::UpdateLapTimingSummary(int32 InCurrentLap, double InLastLapTime, double InBestLapTime, int32 InNextCheckpoint)
{
	CurrentLap = InCurrentLap;
	LastLapTimeSeconds = InLastLapTime;
	BestLapTimeSeconds = InBestLapTime;
	NextCheckpointIndex = InNextCheckpoint;
}
