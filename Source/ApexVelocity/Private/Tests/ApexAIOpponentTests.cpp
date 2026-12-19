#if WITH_DEV_AUTOMATION_TESTS

#include "AI/ApexAIController.h"
#include "AI/ApexAITypes.h"
#include "AI/ApexRacingLineSolver.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/ApexGameModeBase.h"
#include "Core/ApexGameStateBase.h"
#include "Core/ApexPlayerState.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Track/ApexTrackManager.h"
#include "Track/ApexTrackSpline.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FApexAIOpponentSystemTest,
	"ApexVelocity.AI.RacingLineDrivingAndRacecraft",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FApexAIOpponentSystemTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Created AI test world"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* TestWorld = WorldWrapper.GetTestWorld();
	if (!TestWorld)
	{
		return false;
	}

	TestWorld->GetWorldSettings()->DefaultGameMode = AApexGameModeBase::StaticClass();
	TestTrue(TEXT("Initialized GameMode"), TestWorld->SetGameMode(FURL(nullptr, TEXT("/Game/ApexVelocity/Maps/L_TestCircuit"), TRAVEL_Absolute)));

	AApexGameModeBase* GM = TestWorld->GetAuthGameMode<AApexGameModeBase>();
	TestNotNull(TEXT("AuthGameMode is AApexGameModeBase"), GM);
	if (!GM)
	{
		WorldWrapper.DestroyTestWorld(false);
		return false;
	}

	FString InitError;
	GM->InitGame(TEXT("/Game/ApexVelocity/Maps/L_TestCircuit"), TEXT("?Laps=2?AI=2"), InitError);
	TestEqual(TEXT("URL ?AI=2 configured 2 AI opponents"), GM->GetAIOpponentCount(), 2);

	AApexTrackSpline* TrackSpline = TestWorld->SpawnActor<AApexTrackSpline>(FVector::ZeroVector, FRotator::ZeroRotator);
	AApexTrackManager* TrackManager = TestWorld->SpawnActor<AApexTrackManager>(FVector::ZeroVector, FRotator::ZeroRotator);
	TestNotNull(TEXT("TrackSpline spawned"), TrackSpline);
	TestNotNull(TEXT("TrackManager spawned"), TrackManager);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());

	AApexGameStateBase* GS = TestWorld->GetGameState<AApexGameStateBase>();
	TestNotNull(TEXT("GameState valid"), GS);

	// 1. Verify Optimal Racing Line & Braking Zone Solver
	UApexRacingLineSolver* Solver = TrackManager ? TrackManager->GetRacingLineSolver() : nullptr;
	TestNotNull(TEXT("TrackManager built RacingLineSolver"), Solver);
	if (Solver)
	{
		TestTrue(TEXT("RacingLineSolver built"), Solver->IsBuilt());
		TestTrue(TEXT("Solver sampled > 100 closed-loop nodes"), Solver->GetNodeCount() > 100);

		float MinSpeed = 999.0f;
		float MaxSpeed = 0.0f;
		float MaxAbsOffset = 0.0f;
		for (const FApexRacingLineNode& Node : Solver->GetNodes())
		{
			MinSpeed = FMath::Min(MinSpeed, Node.TargetSpeedKMH);
			MaxSpeed = FMath::Max(MaxSpeed, Node.TargetSpeedKMH);
			MaxAbsOffset = FMath::Max(MaxAbsOffset, FMath::Abs(Node.OptimalLateralOffsetCm));
		}

		AddInfo(FString::Printf(TEXT("Racing Line Solver (%d nodes): MinCorner=%.1f km/h, MaxStraight=%.1f km/h, MaxApexOffset=%.1f cm"),
			Solver->GetNodeCount(), MinSpeed, MaxSpeed, MaxAbsOffset));

		TestTrue(TEXT("Solver identifies high-speed straights (> 220 km/h)"), MaxSpeed > 220.0f);
		TestTrue(TEXT("Solver identifies technical corner braking zones (< 160 km/h)"), MinSpeed < 160.0f);
		TestTrue(TEXT("Solver shifts laterally toward apexes (> 200 cm)"), MaxAbsOffset > 200.0f);
		TestTrue(TEXT("Solver keeps lateral offsets within safe track margin"), MaxAbsOffset <= Solver->GetMaxUsableHalfWidthCm() + 1.0f);
	}

	// 2. Verify AI Opponents Spawned on Grid with PlayerStates & Standings
	TArray<AApexAIController*> AIControllers;
	for (TActorIterator<AApexAIController> It(TestWorld); It; ++It)
	{
		AIControllers.Add(*It);
	}
	TestEqual(TEXT("Spawned 2 AApexAIController opponents"), AIControllers.Num(), 2);

	if (GS)
	{
		TestEqual(TEXT("Standings includes both AI opponents"), GS->GetStandings().Num(), 2);
	}

	// 3. Verify AI Launch, Automatic Shifting, Steering & Acceleration on L_TestCircuit
	GM->ForceLightsOut();
	constexpr float FixedDt = 1.0f / 60.0f;
	for (int32 Step = 0; Step < 360; ++Step) // 6.0 seconds of real Chaos AI driving
	{
		WorldWrapper.TickTestWorld(FixedDt);
	}

	if (AIControllers.Num() >= 2)
	{
		AApexFormulaVehicle* LeadAI = Cast<AApexFormulaVehicle>(AIControllers[0]->GetPawn());
		AApexFormulaVehicle* SecondAI = Cast<AApexFormulaVehicle>(AIControllers[1]->GetPawn());
		TestNotNull(TEXT("AI 0 possesses AApexFormulaVehicle"), LeadAI);
		TestNotNull(TEXT("AI 1 possesses AApexFormulaVehicle"), SecondAI);

		if (LeadAI && SecondAI)
		{
			const float LeadSpeedKMH = LeadAI->GetApexMovement()->GetSpeedKMH();
			const float LeadDistM = TrackSpline->GetDistanceAlongTrack(LeadAI->GetActorLocation()) * 0.01f;
			const float SecondDistM = TrackSpline->GetDistanceAlongTrack(SecondAI->GetActorLocation()) * 0.01f;

			AddInfo(FString::Printf(TEXT("After 6.0s AI Race: AI_0 Dist=%.1f m Speed=%.1f km/h Gear=%d | AI_1 Dist=%.1f m Speed=%.1f km/h"),
				LeadDistM, LeadSpeedKMH, LeadAI->GetApexMovement()->GetCurrentGear(),
				SecondDistM, SecondAI->GetApexMovement()->GetSpeedKMH()));

			TestTrue(TEXT("AI 0 accelerated past 60 km/h"), LeadSpeedKMH > 60.0f);
			TestTrue(TEXT("AI 0 advanced > 80 m down track"), LeadDistM > 80.0f && LeadDistM < 1200.0f);
			TestTrue(TEXT("AI 0 stayed within circuit track limits"), TrackSpline->IsWithinTrackLimits(LeadAI->GetActorLocation(), 150.0f));
			TestTrue(TEXT("AI 1 accelerated past 60 km/h"), SecondAI->GetApexMovement()->GetSpeedKMH() > 60.0f);
			TestTrue(TEXT("AI 1 stayed within circuit track limits"), TrackSpline->IsWithinTrackLimits(SecondAI->GetActorLocation(), 150.0f));
		}

		// 4. Verify Overtaking & Defending Tactical Behaviors Deterministically
		AApexAIController* AI0 = AIControllers[0];
		AApexAIController* AI1 = AIControllers[1];
		AApexFormulaVehicle* Pawn0 = Cast<AApexFormulaVehicle>(AI0->GetPawn());
		AApexFormulaVehicle* Pawn1 = Cast<AApexFormulaVehicle>(AI1->GetPawn());

		if (Pawn0 && Pawn1 && Solver)
		{
			// Place Pawn1 18m directly ahead of Pawn0 on the racing line moving slower -> AI0 triggers Overtaking
			const float Dist0 = 15000.0f;
			const FApexRacingLineNode Node0 = Solver->SampleAtDistance(Dist0);
			const FApexRacingLineNode NodeAhead = Solver->SampleAtDistance(Dist0 + 1800.0f);
			const FApexRacingLineNode NodeBehind = Solver->SampleAtDistance(Dist0 - 900.0f);

			Pawn0->SetActorLocationAndRotation(Node0.OptimalLocation + FVector(0, 0, 10.0f), Node0.TrackForward.Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
			Pawn1->SetActorLocationAndRotation(NodeAhead.OptimalLocation + FVector(0, 0, 10.0f), NodeAhead.TrackForward.Rotation(), false, nullptr, ETeleportType::TeleportPhysics);

			Pawn0->GetMesh()->SetPhysicsLinearVelocity(Node0.TrackForward * (165.0f / 3.6f * 100.0f));
			Pawn1->GetMesh()->SetPhysicsLinearVelocity(NodeAhead.TrackForward * (95.0f / 3.6f * 100.0f));

			AI0->ResetAIState();
			const FApexAIDrivingCommand OvertakeCmd = AI0->ComputeDrivingCommand(0.0f);
			TestEqual(TEXT("AI0 enters Overtaking state when blocked ahead"), OvertakeCmd.BehaviorState, EApexAIBehaviorState::Overtaking);
			TestTrue(TEXT("AI0 pulls laterally off center line to pass"), FMath::Abs(OvertakeCmd.TargetLateralOffsetCm - Node0.OptimalLateralOffsetCm) > 100.0f);

			// Place Pawn1 9m directly behind Pawn0 moving faster -> AI0 enters Defending (into Turn 1 approach)
			const float ApproachDist = 41000.0f;
			const FApexRacingLineNode ApproachNode = Solver->SampleAtDistance(ApproachDist);
			const FApexRacingLineNode ChaserNode = Solver->SampleAtDistance(ApproachDist - 900.0f);

			Pawn0->SetActorLocationAndRotation(ApproachNode.OptimalLocation + FVector(0, 0, 10.0f), ApproachNode.TrackForward.Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
			Pawn1->SetActorLocationAndRotation(ChaserNode.OptimalLocation + FVector(0, 0, 10.0f), ChaserNode.TrackForward.Rotation(), false, nullptr, ETeleportType::TeleportPhysics);

			Pawn0->GetMesh()->SetPhysicsLinearVelocity(ApproachNode.TrackForward * (140.0f / 3.6f * 100.0f));
			Pawn1->GetMesh()->SetPhysicsLinearVelocity(ChaserNode.TrackForward * (185.0f / 3.6f * 100.0f));

			AI0->ResetAIState();
			AI0->SetDifficulty(EApexAIDifficulty::Champion);
			const FApexAIDrivingCommand DefendCmd = AI0->ComputeDrivingCommand(0.0f);
			TestEqual(TEXT("AI0 enters Defending state with faster chaser behind"), DefendCmd.BehaviorState, EApexAIBehaviorState::Defending);
		}
	}

	// 5. Verify Difficulty Tier Configs & Runtime Switching
	const FApexAIDifficultyConfig RookieCfg = FApexAIDifficultyConfig::ForDifficulty(EApexAIDifficulty::Rookie);
	const FApexAIDifficultyConfig ProCfg = FApexAIDifficultyConfig::ForDifficulty(EApexAIDifficulty::Pro);
	const FApexAIDifficultyConfig LegendCfg = FApexAIDifficultyConfig::ForDifficulty(EApexAIDifficulty::Legend);

	TestTrue(TEXT("Difficulty speed scales Rookie < Pro < Legend"),
		RookieCfg.TargetSpeedScale < ProCfg.TargetSpeedScale && ProCfg.TargetSpeedScale < LegendCfg.TargetSpeedScale);
	TestTrue(TEXT("Rookie brakes earlier than Legend"),
		RookieCfg.EarlyBrakingMarginMeters > LegendCfg.EarlyBrakingMarginMeters);
	TestTrue(TEXT("Legend is more aggressive overtaking than Rookie"),
		LegendCfg.OvertakeAggression > RookieCfg.OvertakeAggression);

	GM->SetAIDifficulty(EApexAIDifficulty::Legend);
	for (AApexAIController* AI : AIControllers)
	{
		TestEqual(TEXT("GameMode::SetAIDifficulty propagated to AIController"), AI->GetDifficulty(), EApexAIDifficulty::Legend);
	}

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(false);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
