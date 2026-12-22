#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Expansion/ApexCarCatalog.h"
#include "Expansion/ApexChampionshipSubsystem.h"
#include "Expansion/ApexCircuitCatalog.h"
#include "Expansion/ApexExpansionTypes.h"
#include "Expansion/ApexTireAndPitComponent.h"
#include "Graphics/ApexWeatherManager.h"
#include "Tests/AutomationCommon.h"
#include "Track/ApexTrackSpline.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FApexExpansionFullSuiteTest,
	"ApexVelocity.Expansion.CircuitsCarsPitStopsChampionshipAndWeather",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FApexExpansionFullSuiteTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	if (!WorldWrapper.CreateTestWorld(EWorldType::Game))
	{
		AddError(TEXT("Failed to create test world."));
		return false;
	}

	UWorld* TestWorld = WorldWrapper.GetTestWorld();
	TestWorld->InitializeActorsForPlay(TestWorld->URL);
	WorldWrapper.BeginPlayInTestWorld();

	// 1. Six international-inspired racing circuits load valid unique closed-loop splines
	const TArray<FApexCircuitDefinition> Circuits = UApexCircuitCatalog::GetAllCircuits();
	TestEqual(TEXT("Catalog defines 6 international circuits"), Circuits.Num(), 6);

	AApexTrackSpline* TrackSpline = TestWorld->SpawnActor<AApexTrackSpline>(FVector::ZeroVector, FRotator::ZeroRotator);
	TestNotNull(TEXT("Spawned AApexTrackSpline"), TrackSpline);
	if (TrackSpline)
	{
		TSet<int32> RoundedLengths;
		for (const FApexCircuitDefinition& Def : Circuits)
		{
			TrackSpline->LoadCircuitLayout(Def.CircuitId);
			const float LenMeters = TrackSpline->GetTrackLengthCm() * 0.01f;
			TestTrue(*FString::Printf(TEXT("%s spline length > 900m (%.1fm)"), *Def.DisplayName, LenMeters), LenMeters > 900.0f);
			TestEqual(*FString::Printf(TEXT("%s active id matches"), *Def.DisplayName), TrackSpline->GetActiveCircuitId(), Def.CircuitId);
			RoundedLengths.Add(FMath::RoundToInt(LenMeters));
		}
		TestTrue(TEXT("Circuits produce distinct track lengths"), RoundedLengths.Num() >= 5);
	}

	// 2. Five Formula car specs apply distinct aero/mass/powertrain profiles
	const TArray<FApexCarSpecDefinition> Specs = UApexCarCatalog::GetAllCarSpecs();
	TestEqual(TEXT("Catalog defines 5 Formula car specs"), Specs.Num(), 5);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AApexFormulaVehicle* Vehicle = TestWorld->SpawnActor<AApexFormulaVehicle>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	TestNotNull(TEXT("Spawned Formula vehicle"), Vehicle);
	if (Vehicle && Vehicle->GetApexMovement())
	{
		UApexVehicleMovementComponent* Move = Vehicle->GetApexMovement();
		Move->ApplyCarSpec(EApexCarSpecId::ApexV6LowDrag);
		const float LowDragCoeff = Move->GetBaseDragCoefficient();
		Move->ApplyCarSpec(EApexCarSpecId::ApexV6HighDownforce);
		const float HighDownforceDrag = Move->GetBaseDragCoefficient();
		TestTrue(TEXT("High-Downforce spec has higher drag than Low-Drag spec"), HighDownforceDrag > LowDragCoeff);
		TestEqual(TEXT("Active car spec updated to HighDownforce"), Move->GetActiveCarSpec(), EApexCarSpecId::ApexV6HighDownforce);
	}

	// 3. Tire compounds, wear degradation, thermal window, and timed pit stop tire change
	if (Vehicle && Vehicle->GetTireAndPitComponent())
	{
		UApexTireAndPitComponent* TirePit = Vehicle->GetTireAndPitComponent();

		const float SoftDry = UApexTireAndPitComponent::ComputeCompoundGripForWetness(EApexTireCompound::Soft, 0.0f);
		const float MedDry = UApexTireAndPitComponent::ComputeCompoundGripForWetness(EApexTireCompound::Medium, 0.0f);
		const float HardDry = UApexTireAndPitComponent::ComputeCompoundGripForWetness(EApexTireCompound::Hard, 0.0f);
		TestTrue(TEXT("Dry compound grip order: Soft > Medium > Hard"), SoftDry > MedDry && MedDry > HardDry);

		const float WetRain = UApexTireAndPitComponent::ComputeCompoundGripForWetness(EApexTireCompound::Wet, 1.0f);
		const float SoftRain = UApexTireAndPitComponent::ComputeCompoundGripForWetness(EApexTireCompound::Soft, 1.0f);
		TestTrue(TEXT("Heavy rain grip: Wet > Soft"), WetRain > SoftRain);

		TirePit->FitTireCompound(EApexTireCompound::Soft);
		TestEqual(TEXT("Fresh Soft health == 100%"), TirePit->GetTireHealthPct(), 100.0f);
		for (int32 i = 0; i < 30; ++i)
		{
			TirePit->SimulateTireStep(240.0f, 1.8f, 0.0f, 1.0f);
		}
		TestTrue(TEXT("Soft tires degraded under high load"), TirePit->GetTireHealthPct() < 80.0f);

		TirePit->RequestPitStop(EApexTireCompound::Hard);
		TestTrue(TEXT("Pit stop requested"), TirePit->IsPitStopRequested());
		TirePit->BeginPitStop();
		TestTrue(TEXT("Vehicle entered pit stop with speed limiter"), TirePit->IsInPitStop() && TirePit->IsPitSpeedLimiterActive());
		TirePit->CompletePitStop();
		TestFalse(TEXT("Pit stop completed cleanly"), TirePit->IsInPitStop());
		TestEqual(TEXT("Fitted fresh Hard compound"), TirePit->GetCurrentCompound(), EApexTireCompound::Hard);
		TestEqual(TEXT("Restored 100% tire health"), TirePit->GetTireHealthPct(), 100.0f);
		TestEqual(TEXT("PitStopsCompleted == 1"), TirePit->GetPitStopsCompleted(), 1);
	}

	// 4. Dynamic weather evolution cycles cleanly
	AApexWeatherManager* Weather = TestWorld->SpawnActor<AApexWeatherManager>(FVector::ZeroVector, FRotator::ZeroRotator);
	TestNotNull(TEXT("Spawned AApexWeatherManager"), Weather);
	if (Weather)
	{
		Weather->SetWeatherCondition(EApexWeatherCondition::Clear, 0.0f);
		Weather->EnableDynamicWeatherCycle(true, 10.0f);
		TestTrue(TEXT("Dynamic weather cycle enabled"), Weather->IsDynamicWeatherCycleEnabled());
		Weather->AdvanceWeatherStage(0.0f);
		TestEqual(TEXT("Advanced weather Clear -> Overcast"), Weather->GetWeatherCondition(), EApexWeatherCondition::Overcast);
		Weather->AdvanceWeatherStage(0.0f);
		TestEqual(TEXT("Advanced weather Overcast -> LightRain"), Weather->GetWeatherCondition(), EApexWeatherCondition::LightRain);
		Weather->AdvanceWeatherStage(0.0f);
		TestEqual(TEXT("Advanced weather LightRain -> HeavyRain"), Weather->GetWeatherCondition(), EApexWeatherCondition::HeavyRain);
		TestEqual(TEXT("HeavyRain wetness == 1.0"), Weather->GetCurrentWetness(), 1.0f);
	}

	// 5. 6-Round FIA Championship & Career Mode Progression
	if (UGameInstance* GI = TestWorld->GetGameInstance())
	{
		if (UApexChampionshipSubsystem* Champ = GI->GetSubsystem<UApexChampionshipSubsystem>())
		{
			Champ->StartCareer(TEXT("Aayush_Apex"));
			Champ->StartChampionship(TEXT("Aayush_Apex"), { TEXT("Vance"), TEXT("Sato"), TEXT("Moreau") });
			TestEqual(TEXT("Championship calendar has 6 rounds"), Champ->GetTotalRounds(), 6);
			TestEqual(TEXT("Round 0 circuit is Silverhurst"), Champ->GetCurrentRoundCircuit(), EApexCircuitId::Silverhurst);

			Champ->RecordRoundResult({ TEXT("Aayush_Apex"), TEXT("Vance"), TEXT("Sato"), TEXT("Moreau") }, TEXT("Aayush_Apex"));
			const TArray<FApexChampionshipEntry>& Standings = Champ->GetChampionshipStandings();
			TestEqual(TEXT("P1 + Fastest Lap == 26 FIA points"), Standings[0].Points, 26);
			TestEqual(TEXT("P2 == 18 FIA points"), Standings[1].Points, 18);

			TestTrue(TEXT("Advance Round 0 -> 1"), Champ->AdvanceToNextRound());
			TestEqual(TEXT("Round 1 circuit is MonteRiviera"), Champ->GetCurrentRoundCircuit(), EApexCircuitId::MonteRiviera);

			Champ->RecordCareerRaceFinish(1, true);
			Champ->RecordCareerRaceFinish(1, false);
			const FApexCareerProfile& Profile = Champ->GetCareerProfile();
			TestEqual(TEXT("Career wins == 2"), Profile.CareerWins, 2);
			TestTrue(TEXT("Career XP earned and upgraded tier"), Profile.ReputationXP >= 350 && Profile.Tier != EApexCareerTier::Rookie);
			TestTrue(TEXT("Unlocked LowDrag spec via career reputation"), Champ->IsCarSpecUnlocked(EApexCarSpecId::ApexV6LowDrag));
		}
	}

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(false);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
