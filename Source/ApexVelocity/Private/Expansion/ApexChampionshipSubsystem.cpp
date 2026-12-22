#include "Expansion/ApexChampionshipSubsystem.h"
#include "Expansion/ApexCarCatalog.h"
#include "Expansion/ApexCircuitCatalog.h"

void UApexChampionshipSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Calendar.Reset();
	for (const FApexCircuitDefinition& Circuit : UApexCircuitCatalog::GetAllCircuits())
	{
		Calendar.Add(Circuit.CircuitId);
	}

	StartCareer(TEXT("Apex Rookie"));
}

int32 UApexChampionshipSubsystem::GetFIAPointsForPosition(int32 Position1Based)
{
	static const int32 PointsTable[] = { 25, 18, 15, 12, 10, 8, 6, 4, 2, 1 };
	const int32 Idx = Position1Based - 1;
	return (Idx >= 0 && Idx < UE_ARRAY_COUNT(PointsTable)) ? PointsTable[Idx] : 0;
}

void UApexChampionshipSubsystem::StartChampionship(const FString& PlayerName, const TArray<FString>& AIDriverNames)
{
	Calendar.Reset();
	for (const FApexCircuitDefinition& Circuit : UApexCircuitCatalog::GetAllCircuits())
	{
		Calendar.Add(Circuit.CircuitId);
	}

	Standings.Reset();
	CurrentRoundIndex = 0;
	bChampionshipFinished = false;

	FApexChampionshipEntry PlayerEntry;
	PlayerEntry.DriverName = PlayerName.IsEmpty() ? TEXT("Player") : PlayerName;
	PlayerEntry.TeamLiveryIndex = 0;
	Standings.Add(PlayerEntry);

	for (int32 i = 0; i < AIDriverNames.Num(); ++i)
	{
		FApexChampionshipEntry AIEntry;
		AIEntry.DriverName = AIDriverNames[i];
		AIEntry.TeamLiveryIndex = (i + 1) % 6;
		Standings.Add(AIEntry);
	}

	OnChampionshipUpdated.Broadcast();
}

void UApexChampionshipSubsystem::RecordRoundResult(const TArray<FString>& FinishingOrderNames, const FString& FastestLapDriverName)
{
	for (int32 i = 0; i < FinishingOrderNames.Num(); ++i)
	{
		const FString& Name = FinishingOrderNames[i];
		const int32 Pos = i + 1;
		FApexChampionshipEntry* Entry = Standings.FindByPredicate([&Name](const FApexChampionshipEntry& E) { return E.DriverName == Name; });
		if (!Entry)
		{
			FApexChampionshipEntry NewE;
			NewE.DriverName = Name;
			NewE.TeamLiveryIndex = Standings.Num() % 6;
			Entry = &Standings.Add_GetRef(NewE);
		}

		Entry->Points += GetFIAPointsForPosition(Pos);
		++Entry->RacesCompleted;
		if (Pos == 1)
		{
			++Entry->Wins;
		}
		if (Pos <= 3)
		{
			++Entry->Podiums;
		}
		if (!FastestLapDriverName.IsEmpty() && Entry->DriverName == FastestLapDriverName && Pos <= 10)
		{
			Entry->Points += 1;
			++Entry->FastestLaps;
		}
	}

	Standings.Sort([](const FApexChampionshipEntry& A, const FApexChampionshipEntry& B)
	{
		if (A.Points != B.Points) { return A.Points > B.Points; }
		if (A.Wins != B.Wins) { return A.Wins > B.Wins; }
		return A.Podiums > B.Podiums;
	});

	OnChampionshipUpdated.Broadcast();
}

bool UApexChampionshipSubsystem::AdvanceToNextRound()
{
	if (bChampionshipFinished || Calendar.Num() == 0)
	{
		return false;
	}

	if (CurrentRoundIndex + 1 >= Calendar.Num())
	{
		bChampionshipFinished = true;
		OnChampionshipUpdated.Broadcast();
		return false;
	}

	++CurrentRoundIndex;
	OnChampionshipUpdated.Broadcast();
	return true;
}

EApexCircuitId UApexChampionshipSubsystem::GetCurrentRoundCircuit() const
{
	return Calendar.IsValidIndex(CurrentRoundIndex) ? Calendar[CurrentRoundIndex] : EApexCircuitId::Silverhurst;
}

void UApexChampionshipSubsystem::StartCareer(const FString& DriverName)
{
	CareerProfile = FApexCareerProfile();
	CareerProfile.DriverName = DriverName.IsEmpty() ? TEXT("Apex Rookie") : DriverName;
	CareerProfile.SeasonNumber = 1;
	CareerProfile.Tier = EApexCareerTier::Rookie;
	CareerProfile.ReputationXP = 0;
	CareerProfile.TeamBudgetCredits = 100000;
	CareerProfile.ContractTargetPosition = 5;
	CareerProfile.UnlockedCarSpecs = { EApexCarSpecId::ApexV6Standard };
	UpdateCareerTierAndUnlocks();
}

void UApexChampionshipSubsystem::RecordCareerRaceFinish(int32 FinishPosition1Based, bool bFastestLap)
{
	const int32 Pos = FMath::Max(1, FinishPosition1Based);
	const int32 Points = GetFIAPointsForPosition(Pos) + (bFastestLap ? 1 : 0);

	CareerProfile.ReputationXP += 40 + Points * 8;
	CareerProfile.TeamBudgetCredits += 25000 + Points * 6000;

	if (Pos == 1)
	{
		++CareerProfile.CareerWins;
	}
	if (Pos <= 3)
	{
		++CareerProfile.CareerPodiums;
	}
	if (Pos <= CareerProfile.ContractTargetPosition)
	{
		++CareerProfile.ContractsCompleted;
		CareerProfile.ReputationXP += 75;
		CareerProfile.TeamBudgetCredits += 50000;
		CareerProfile.ContractTargetPosition = FMath::Max(1, CareerProfile.ContractTargetPosition - 1);
	}

	UpdateCareerTierAndUnlocks();
}

void UApexChampionshipSubsystem::UpdateCareerTierAndUnlocks()
{
	if (CareerProfile.ReputationXP >= 600)
	{
		CareerProfile.Tier = EApexCareerTier::Champion;
	}
	else if (CareerProfile.ReputationXP >= 350)
	{
		CareerProfile.Tier = EApexCareerTier::FrontRunner;
	}
	else if (CareerProfile.ReputationXP >= 150)
	{
		CareerProfile.Tier = EApexCareerTier::Midfield;
	}
	else
	{
		CareerProfile.Tier = EApexCareerTier::Rookie;
	}

	for (const FApexCarSpecDefinition& Spec : UApexCarCatalog::GetAllCarSpecs())
	{
		if (CareerProfile.ReputationXP >= Spec.RequiredReputation)
		{
			CareerProfile.UnlockedCarSpecs.AddUnique(Spec.SpecId);
		}
	}
}

bool UApexChampionshipSubsystem::IsCarSpecUnlocked(EApexCarSpecId SpecId) const
{
	return CareerProfile.UnlockedCarSpecs.Contains(SpecId);
}
