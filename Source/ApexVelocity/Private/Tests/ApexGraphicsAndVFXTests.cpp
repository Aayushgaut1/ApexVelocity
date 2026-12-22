#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Graphics/ApexGraphicsProfileLibrary.h"
#include "Graphics/ApexGraphicsTypes.h"
#include "Graphics/ApexSkidMarkComponent.h"
#include "Graphics/ApexVehicleVisualsComponent.h"
#include "Graphics/ApexWeatherManager.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/AutomationTest.h"
#include "NiagaraSystem.h"
#include "Tests/AutomationCommon.h"
#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FApexGraphicsAndVFXTest,
	"ApexVelocity.Graphics.AssetsVisualsWeatherAndProfiling",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FApexGraphicsAndVFXTest::RunTest(const FString& Parameters)
{
	// 1. Verify PBR Materials, Weather MPC, Nanite StaticMeshes, and Niagara Systems load cleanly
	const TCHAR* RequiredMaterials[] =
	{
		TEXT("/Game/ApexVelocity/Materials/M_TrackVertexColor.M_TrackVertexColor"),
		TEXT("/Game/ApexVelocity/Materials/M_ApexCarLivery.M_ApexCarLivery"),
		TEXT("/Game/ApexVelocity/Materials/M_ApexCarbonFiber.M_ApexCarbonFiber"),
		TEXT("/Game/ApexVelocity/Materials/M_ApexTitanium.M_ApexTitanium"),
		TEXT("/Game/ApexVelocity/Materials/M_ApexBrakeDiscGlow.M_ApexBrakeDiscGlow"),
		TEXT("/Game/ApexVelocity/Materials/M_ApexEmissiveLight.M_ApexEmissiveLight"),
		TEXT("/Game/ApexVelocity/Materials/M_ApexSkidMark.M_ApexSkidMark"),
		TEXT("/Game/ApexVelocity/Materials/M_ApexArchitectureConcrete.M_ApexArchitectureConcrete"),
		TEXT("/Game/ApexVelocity/Materials/M_ApexGrassTerrain.M_ApexGrassTerrain")
	};
	for (const TCHAR* MatPath : RequiredMaterials)
	{
		TestNotNull(FString::Printf(TEXT("Loaded Material %s"), MatPath), LoadObject<UMaterialInterface>(nullptr, MatPath));
	}

	UMaterialParameterCollection* WeatherMPC = LoadObject<UMaterialParameterCollection>(
		nullptr, TEXT("/Game/ApexVelocity/Materials/MPC_ApexWeather.MPC_ApexWeather"));
	TestNotNull(TEXT("Loaded MPC_ApexWeather"), WeatherMPC);

	const TCHAR* NaniteMeshes[] =
	{
		TEXT("/Game/ApexVelocity/Meshes/SM_ApexFormulaBody.SM_ApexFormulaBody"),
		TEXT("/Game/ApexVelocity/Meshes/SM_ApexRearWingFlap.SM_ApexRearWingFlap"),
		TEXT("/Game/ApexVelocity/Meshes/SM_ApexGrandstand.SM_ApexGrandstand"),
		TEXT("/Game/ApexVelocity/Meshes/SM_ApexPitBuilding.SM_ApexPitBuilding"),
		TEXT("/Game/ApexVelocity/Meshes/SM_ApexTrackLightTower.SM_ApexTrackLightTower"),
		TEXT("/Game/ApexVelocity/Meshes/SM_ApexStartGantry.SM_ApexStartGantry")
	};
	for (const TCHAR* MeshPath : NaniteMeshes)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath);
		TestNotNull(FString::Printf(TEXT("Loaded StaticMesh %s"), MeshPath), Mesh);
		if (Mesh)
		{
			TestTrue(FString::Printf(TEXT("Nanite enabled on %s"), MeshPath), Mesh->IsNaniteEnabled());
		}
	}

	const TCHAR* VFXAssets[] =
	{
		TEXT("/Game/ApexVelocity/VFX/NS_TireSmoke.NS_TireSmoke"),
		TEXT("/Game/ApexVelocity/VFX/NS_FloorSparks.NS_FloorSparks"),
		TEXT("/Game/ApexVelocity/VFX/NS_RainPrecipitation.NS_RainPrecipitation"),
		TEXT("/Game/ApexVelocity/VFX/NS_RainSpray.NS_RainSpray")
	};
	for (const TCHAR* VFXPath : VFXAssets)
	{
		TestNotNull(FString::Printf(TEXT("Loaded NiagaraSystem %s"), VFXPath), LoadObject<UNiagaraSystem>(nullptr, VFXPath));
	}

	// 2. Test World setup for Visuals, SkidMarks, Weather & Graphics Profiling
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Created Graphics TestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* TestWorld = WorldWrapper.GetTestWorld();
	if (!TestWorld)
	{
		return false;
	}
	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AApexFormulaVehicle* Vehicle = TestWorld->SpawnActor<AApexFormulaVehicle>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	TestNotNull(TEXT("Spawned AApexFormulaVehicle"), Vehicle);

	if (Vehicle)
	{
		UApexVehicleVisualsComponent* Visuals = Vehicle->GetVehicleVisualsComponent();
		UApexSkidMarkComponent* SkidMarks = Vehicle->GetSkidMarkComponent();
		TestNotNull(TEXT("VehicleVisualsComponent attached"), Visuals);
		TestNotNull(TEXT("SkidMarkComponent attached"), SkidMarks);

		if (Visuals)
		{
			Visuals->ApplyTeamLivery(2);
			TestEqual(TEXT("Applied Team 2 Livery"), Visuals->GetTeamLiveryIndex(), 2);
			TestNotNull(TEXT("FormulaBodyworkMesh created"), Visuals->GetChassisBodyMesh());
			TestNotNull(TEXT("RearWingDRSFlapMesh created"), Visuals->GetRearWingFlapMesh());
			TestNotNull(TEXT("FormulaSteeringWheelMesh created"), Visuals->GetSteeringWheelMesh());

			// High-speed DRS + braking + wheel slip + steering -> checks flap rotation, rotor glow, sparks, tire smoke, wheel spin & steering wheel
			Visuals->UpdateVisualsFromState(245.0f, 0.95f, true, true, 0.0f, 0.5f, 0.65f, 0.92f);
			TestTrue(TEXT("DRS flap rotated open (> 18 deg)"), Visuals->GetDRSFlapAngleDeg() > 18.0f);
			TestTrue(TEXT("Carbon brake rotor heated (> 0.5)"), Visuals->GetBrakeHeatLevel() > 0.5f);
			TestTrue(TEXT("Floor sparks active at > 205 km/h"), Visuals->AreSparksActive());
			TestTrue(TEXT("Dry tire smoke active under wheel slip"), Visuals->AreTireSmokeActive());
			TestFalse(TEXT("Rain spray off when dry"), Visuals->IsRainSprayActive());
			TestTrue(TEXT("Tyres animated rolling spin"), FMath::Abs(Visuals->GetWheelSpinAngleDeg(0)) > 10.0f);
			TestTrue(TEXT("Front tyres turned right"), Visuals->GetWheelSteerAngleDeg(0) > 10.0f);
			TestTrue(TEXT("Cockpit steering wheel rotated with input"), Visuals->GetSteeringWheelRollDeg() > 40.0f);

			// Wet track -> rain spray activates cleanly
			Visuals->UpdateVisualsFromState(140.0f, 0.0f, false, false, 0.85f, 0.5f);
			TestTrue(TEXT("Wet rain spray active when Wetness > 0.15 and speed > 55 km/h"), Visuals->IsRainSprayActive());
		}

		if (SkidMarks)
		{
			// Simulate sliding along X for rear left (2) and rear right (3) wheels
			for (int32 Step = 0; Step < 5; ++Step)
			{
				const float X = static_cast<float>(Step) * 100.0f;
				SkidMarks->RecordWheelContactSkid(2, FVector(X, -82.0f, 0.0f), FVector::ForwardVector, 0.9f);
				SkidMarks->RecordWheelContactSkid(3, FVector(X, 82.0f, 0.0f), FVector::ForwardVector, 0.9f);
			}
			TestEqual(TEXT("Generated 8 continuous tire skid quads across 2 tires"), SkidMarks->GetActiveSkidQuadCount(), 8);
		}
	}

	// 3. Weather Manager -> MPC_ApexWeather wetness & tire grip scaling
	AApexWeatherManager* WeatherMgr = TestWorld->SpawnActor<AApexWeatherManager>(FVector::ZeroVector, FRotator::ZeroRotator);
	TestNotNull(TEXT("Spawned AApexWeatherManager"), WeatherMgr);
	if (WeatherMgr && WeatherMPC)
	{
		WeatherMgr->SetWeatherCondition(EApexWeatherCondition::HeavyRain, 0.0f);
		TestEqual(TEXT("Weather condition set to HeavyRain"), WeatherMgr->GetWeatherCondition(), EApexWeatherCondition::HeavyRain);
		TestTrue(TEXT("Wetness == 1.0 in HeavyRain"), FMath::IsNearlyEqual(WeatherMgr->GetCurrentWetness(), 1.0f, 0.01f));
		TestTrue(TEXT("Wet track reduces tire grip scale to 0.85"), FMath::IsNearlyEqual(WeatherMgr->GetWetTrackGripScale(), 0.85f, 0.01f));

		float MPCWetness = 0.0f;
		if (UMaterialParameterCollectionInstance* MPCInst = TestWorld->GetParameterCollectionInstance(WeatherMPC))
		{
			MPCInst->GetScalarParameterValue(TEXT("Wetness"), MPCWetness);
		}
		TestTrue(TEXT("MPC_ApexWeather Wetness synced to 1.0"), FMath::IsNearlyEqual(MPCWetness, 1.0f, 0.01f));

		if (Vehicle && Vehicle->GetApexMovement())
		{
			TestTrue(TEXT("VehicleMovement received 0.85 wet grip scale"),
				FMath::IsNearlyEqual(Vehicle->GetApexMovement()->GetWeatherGripScale(), 0.85f, 0.01f));
		}

		WeatherMgr->SetWeatherCondition(EApexWeatherCondition::Clear, 0.0f);
		TestTrue(TEXT("Restoring Clear weather restores 1.0 dry grip"), FMath::IsNearlyEqual(WeatherMgr->GetWetTrackGripScale(), 1.0f, 0.01f));
	}

	// 4. Graphics Scalability Presets & RTX 4060 8GB VRAM Profiling Snapshot
	UApexGraphicsProfileLibrary::ApplyGraphicsQualityPreset(TestWorld, EApexGraphicsQualityPreset::High);
	const FApexGraphicsPerformanceSnapshot Snap = UApexGraphicsProfileLibrary::GetGraphicsPerformanceSnapshot(TestWorld);
	AddInfo(FString::Printf(
		TEXT("Graphics Profile: Preset=High, Pool=%dMB, ScreenPct=%.0f%%, SoftLumen=%d, VSM=%d, Nanite=%d, TSR=%d, SkidQuads=%d"),
		Snap.StreamingPoolSizeMB, Snap.ScreenPercentage,
		Snap.bSoftwareLumenEnabled ? 1 : 0, Snap.bVirtualShadowMapsEnabled ? 1 : 0,
		Snap.bNaniteEnabled ? 1 : 0, Snap.bTSREnabled ? 1 : 0, Snap.ActiveSkidMarkQuads));

	TestTrue(TEXT("Software Lumen active (RTX 4060 budget safe)"), Snap.bSoftwareLumenEnabled);
	TestTrue(TEXT("Virtual Shadow Maps active"), Snap.bVirtualShadowMapsEnabled);
	TestTrue(TEXT("Nanite active"), Snap.bNaniteEnabled);
	TestTrue(TEXT("TSR active"), Snap.bTSREnabled);
	TestTrue(TEXT("Texture streaming pool <= 3584 MB"), Snap.StreamingPoolSizeMB <= 3584);

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(false);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
