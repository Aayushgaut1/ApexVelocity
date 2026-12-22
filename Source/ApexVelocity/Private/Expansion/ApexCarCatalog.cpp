#include "Expansion/ApexCarCatalog.h"

TArray<FApexCarSpecDefinition> UApexCarCatalog::GetAllCarSpecs()
{
	TArray<FApexCarSpecDefinition> Specs;
	Specs.Reserve(5);
	Specs.Add(GetCarSpec(EApexCarSpecId::ApexV6Standard));
	Specs.Add(GetCarSpec(EApexCarSpecId::ApexV6LowDrag));
	Specs.Add(GetCarSpec(EApexCarSpecId::ApexV6HighDownforce));
	Specs.Add(GetCarSpec(EApexCarSpecId::ApexV6LightHybrid));
	Specs.Add(GetCarSpec(EApexCarSpecId::ApexV6Endurance));
	return Specs;
}

FApexCarSpecDefinition UApexCarCatalog::GetCarSpec(EApexCarSpecId SpecId)
{
	FApexCarSpecDefinition Def;
	Def.SpecId = SpecId;

	switch (SpecId)
	{
	case EApexCarSpecId::ApexV6Standard:
		Def.DisplayName = TEXT("Apex V6 Standard");
		Def.Description = TEXT("Balanced Formula chassis calibrated for all-round championship circuits.");
		Def.ChassisMassKg = 798.0f;
		Def.PeakTorqueNm = 1150.0f;
		Def.BaseDragCoefficient = 0.78f;
		Def.DRSDragCoefficient = 0.54f;
		Def.BaseDownforceCoefficient = 2.65f;
		Def.DRSDownforceCoefficient = 2.05f;
		Def.TireWearMultiplier = 1.00f;
		Def.DefaultTeamLiveryIndex = 0;
		Def.RequiredReputation = 0;
		break;

	case EApexCarSpecId::ApexV6LowDrag:
		Def.DisplayName = TEXT("Apex V6 Low-Drag");
		Def.Description = TEXT("Trimmed rear wing aero built for blistering straight-line top speed.");
		Def.ChassisMassKg = 798.0f;
		Def.PeakTorqueNm = 1190.0f;
		Def.BaseDragCoefficient = 0.64f;
		Def.DRSDragCoefficient = 0.44f;
		Def.BaseDownforceCoefficient = 2.10f;
		Def.DRSDownforceCoefficient = 1.65f;
		Def.TireWearMultiplier = 1.05f;
		Def.DefaultTeamLiveryIndex = 4;
		Def.RequiredReputation = 150;
		break;

	case EApexCarSpecId::ApexV6HighDownforce:
		Def.DisplayName = TEXT("Apex V6 High-Downforce");
		Def.Description = TEXT("Maximum floor and wing load tailored for tight street hairpins and chicanes.");
		Def.ChassisMassKg = 802.0f;
		Def.PeakTorqueNm = 1135.0f;
		Def.BaseDragCoefficient = 0.90f;
		Def.DRSDragCoefficient = 0.64f;
		Def.BaseDownforceCoefficient = 3.25f;
		Def.DRSDownforceCoefficient = 2.50f;
		Def.TireWearMultiplier = 1.12f;
		Def.DefaultTeamLiveryIndex = 3;
		Def.RequiredReputation = 250;
		break;

	case EApexCarSpecId::ApexV6LightHybrid:
		Def.DisplayName = TEXT("Apex V6 Lightweight Hybrid");
		Def.Description = TEXT("Razor-sharp agility with elevated hybrid torque recovery.");
		Def.ChassisMassKg = 792.0f;
		Def.PeakTorqueNm = 1175.0f;
		Def.BaseDragCoefficient = 0.76f;
		Def.DRSDragCoefficient = 0.52f;
		Def.BaseDownforceCoefficient = 2.75f;
		Def.DRSDownforceCoefficient = 2.12f;
		Def.TireWearMultiplier = 1.08f;
		Def.DefaultTeamLiveryIndex = 2;
		Def.RequiredReputation = 400;
		break;

	case EApexCarSpecId::ApexV6Endurance:
		Def.DisplayName = TEXT("Apex V6 Endurance");
		Def.Description = TEXT("Gentle tire management and stable suspension balance for long stints.");
		Def.ChassisMassKg = 806.0f;
		Def.PeakTorqueNm = 1145.0f;
		Def.BaseDragCoefficient = 0.79f;
		Def.DRSDragCoefficient = 0.56f;
		Def.BaseDownforceCoefficient = 2.60f;
		Def.DRSDownforceCoefficient = 2.02f;
		Def.TireWearMultiplier = 0.78f;
		Def.DefaultTeamLiveryIndex = 5;
		Def.RequiredReputation = 600;
		break;
	}

	return Def;
}
