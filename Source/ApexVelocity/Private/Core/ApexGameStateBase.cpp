#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerState.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

AApexGameStateBase::AApexGameStateBase()
{
}

void AApexGameStateBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AApexGameStateBase, RacePhase);
	DOREPLIFETIME(AApexGameStateBase, TotalRaceLaps);
	DOREPLIFETIME(AApexGameStateBase, CountdownLightsLit);
	DOREPLIFETIME(AApexGameStateBase, bLightsOut);
	DOREPLIFETIME(AApexGameStateBase, RaceStartWorldTimeSeconds);
	DOREPLIFETIME(AApexGameStateBase, RaceElapsedTimeSeconds);
	DOREPLIFETIME(AApexGameStateBase, Standings);
}

void AApexGameStateBase::SetRacePhase(EApexRacePhase NewPhase)
{
	if (RacePhase == NewPhase)
	{
		return;
	}

	RacePhase = NewPhase;
	OnRep_RacePhase();
}

void AApexGameStateBase::SetTotalRaceLaps(int32 InTotalRaceLaps)
{
	TotalRaceLaps = FMath::Max(1, InTotalRaceLaps);
}

void AApexGameStateBase::SetCountdownLightsState(int32 InLightsLit, bool bInLightsOut)
{
	const int32 ClampedLights = FMath::Clamp(InLightsLit, 0, 5);
	if (CountdownLightsLit == ClampedLights && bLightsOut == bInLightsOut)
	{
		return;
	}

	CountdownLightsLit = ClampedLights;
	bLightsOut = bInLightsOut;
	OnRep_CountdownLights();
}

void AApexGameStateBase::SetRaceTiming(double InRaceStartWorldTimeSeconds, double InRaceElapsedTimeSeconds)
{
	RaceStartWorldTimeSeconds = InRaceStartWorldTimeSeconds;
	RaceElapsedTimeSeconds = FMath::Max(0.0, InRaceElapsedTimeSeconds);
}

void AApexGameStateBase::SetStandings(const TArray<FApexDriverStanding>& InStandings)
{
	Standings = InStandings;
	OnRep_Standings();
}

bool AApexGameStateBase::GetStandingForPlayer(const APlayerState* TargetPlayerState, FApexDriverStanding& OutStanding) const
{
	if (!TargetPlayerState)
	{
		return false;
	}

	for (const FApexDriverStanding& Entry : Standings)
	{
		if (Entry.PlayerState.Get() == TargetPlayerState)
		{
			OutStanding = Entry;
			return true;
		}
	}

	return false;
}

void AApexGameStateBase::OnRep_RacePhase()
{
	OnRacePhaseChanged.Broadcast(RacePhase);
}

void AApexGameStateBase::OnRep_CountdownLights()
{
	OnCountdownLightsChanged.Broadcast(CountdownLightsLit);
}

void AApexGameStateBase::OnRep_Standings()
{
	OnStandingsUpdated.Broadcast();
}
