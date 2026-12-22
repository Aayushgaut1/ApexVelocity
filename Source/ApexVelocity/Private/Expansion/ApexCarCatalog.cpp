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
		Def.PeakTorqueNm = 880.0f;
		Def.BaseDragCoefficient = 0.62f;
		Def.DRSDragCoefficient = 0.42f;
		Def.BaseDownforceCoefficient = 3.25f;
		Def.DRSDownforceCoefficient = 2.40f;
		Def.TireWearMultiplier = 1.00f;
		Def.DefaultTeamLiveryIndex = 0;
		Def.RequiredReputation = 0;
		break;

	case EApexCarSpecId::ApexV6LowDrag:
		Def.DisplayName = TEXT("Apex V6 Low-Drag");
		Def.Description = TEXT("Trimmed rear wing aero built for blistering straight-line top speed.");
		Def.ChassisMassKg = 798.0f;
		Def.PeakTorqueNm = 910.0f;
		Def.BaseDragCoefficient = 0.50f;
		Def.DRSDragCoefficient = 0.34f;
		Def.BaseDownforceCoefficient = 2.60f;
		Def.DRSDownforceCoefficient = 1.95f;
		Def.TireWearMultiplier = 1.05f;
		Def.DefaultTeamLiveryIndex = 4;
		Def.RequiredReputation = 150;
		break;

	case EApexCarSpecId::ApexV6HighDownforce:
		Def.DisplayName = TEXT("Apex V6 High-Downforce");
		Def.Description = TEXT("Maximum floor and wing load tailored for tight street hairpins and chicanes.");
		Def.ChassisMassKg = 802.0f;
		Def.PeakTorqueNm = 870.0f;
		Def.BaseDragCoefficient = 0.72f;
		Def.DRSDragCoefficient = 0.50f;
		Def.BaseDownforceCoefficient = 3.95f;
		Def.DRSDownforceCoefficient = 2.95f;
		Def.TireWearMultiplier = 1.12f;
		Def.DefaultTeamLiveryIndex = 3;
		Def.RequiredReputation = 250;
		break;

	case EApexCarSpecId::ApexV6LightHybrid:
		Def.DisplayName = TEXT("Apex V6 Lightweight Hybrid");
		Def.Description = TEXT("Razor-sharp agility with elevated hybrid torque recovery.");
		Def.ChassisMassKg = 792.0f;
		Def.PeakTorqueNm = 900.0f;
		Def.BaseDragCoefficient = 0.60f;
		Def.DRSDragCoefficient = 0.40f;
		Def.BaseDownforceCoefficient = 3.35f;
		Def.DRSDownforceCoefficient = 2.48f;
		Def.TireWearMultiplier = 1.08f;
		Def.DefaultTeamLiveryIndex = 2;
		Def.RequiredReputation = 400;
		break;

	case EApexCarSpecId::ApexV6Endurance:
		Def.DisplayName = TEXT("Apex V6 Endurance");
		Def.Description = TEXT("Gentle tire management and stable suspension balance for long stints.");
		Def.ChassisMassKg = 806.0f;
		Def.PeakTorqueNm = 875.0f;
		Def.BaseDragCoefficient = 0.63f;
		Def.DRSDragCoefficient = 0.43f;
		Def.BaseDownforceCoefficient = 3.18f;
		Def.DRSDownforceCoefficient = 2.36f;
		Def.TireWearMultiplier = 0.78f;
		Def.DefaultTeamLiveryIndex = 5;
		Def.RequiredReputation = 600;
		break;
	}

	return Def;
}
