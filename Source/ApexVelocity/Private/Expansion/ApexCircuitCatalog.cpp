#include "Expansion/ApexCircuitCatalog.h"

TArray<FApexCircuitDefinition> UApexCircuitCatalog::GetAllCircuits()
{
	TArray<FApexCircuitDefinition> Circuits;
	Circuits.Reserve(6);
	Circuits.Add(GetCircuitDefinition(EApexCircuitId::Silverhurst));
	Circuits.Add(GetCircuitDefinition(EApexCircuitId::MonteRiviera));
	Circuits.Add(GetCircuitDefinition(EApexCircuitId::MonzaAutodromo));
	Circuits.Add(GetCircuitDefinition(EApexCircuitId::ArdennesSpa));
	Circuits.Add(GetCircuitDefinition(EApexCircuitId::SuzukaFigure));
	Circuits.Add(GetCircuitDefinition(EApexCircuitId::YasMarinaHarbour));
	return Circuits;
}

FApexCircuitDefinition UApexCircuitCatalog::GetCircuitDefinition(EApexCircuitId CircuitId)
{
	FApexCircuitDefinition Def;
	Def.CircuitId = CircuitId;

	switch (CircuitId)
	{
	case EApexCircuitId::Silverhurst:
		Def.DisplayName = TEXT("Silverhurst Grand Prix");
		Def.CountryCode = TEXT("GBR");
		Def.Description = TEXT("High-speed sweeping British airfield circuit with fast linked S-bends.");
		Def.DefaultLaps = 3;
		Def.RecommendedWeather = EApexWeatherCondition::Overcast;
		Def.DefaultTrackTempC = 24.0f;
		Def.ControlPoints = {
			FVector(0.0f, 0.0f, 0.0f),
			FVector(24000.0f, 0.0f, 0.0f),
			FVector(44000.0f, 0.0f, 0.0f),
			FVector(52000.0f, 5500.0f, 150.0f),
			FVector(46000.0f, 14000.0f, 300.0f),
			FVector(31000.0f, 15500.0f, 350.0f),
			FVector(22000.0f, 24000.0f, 250.0f),
			FVector(8000.0f, 24500.0f, 100.0f),
			FVector(-4000.0f, 18000.0f, 50.0f),
			FVector(-12000.0f, 7000.0f, 0.0f)
		};
		break;

	case EApexCircuitId::MonteRiviera:
		Def.DisplayName = TEXT("Monte Riviera Street");
		Def.CountryCode = TEXT("MCO");
		Def.Description = TEXT("Tight Mediterranean harbour circuit featuring hairpins and rapid elevation changes.");
		Def.DefaultLaps = 4;
		Def.RecommendedWeather = EApexWeatherCondition::Clear;
		Def.DefaultTrackTempC = 36.0f;
		Def.ControlPoints = {
			FVector(0.0f, 0.0f, 0.0f),
			FVector(16000.0f, 0.0f, 0.0f),
			FVector(28000.0f, 3500.0f, 350.0f),
			FVector(34000.0f, 11000.0f, 650.0f),
			FVector(27000.0f, 18000.0f, 520.0f),
			FVector(19000.0f, 13000.0f, 240.0f),
			FVector(12000.0f, 20000.0f, 80.0f),
			FVector(-2000.0f, 18500.0f, 0.0f),
			FVector(-9000.0f, 9500.0f, 0.0f),
			FVector(-7500.0f, 2500.0f, 0.0f)
		};
		break;

	case EApexCircuitId::MonzaAutodromo:
		Def.DisplayName = TEXT("Monza Autodromo");
		Def.CountryCode = TEXT("ITA");
		Def.Description = TEXT("Temple of speed: blistering straights, heavy-braking chicanes, and long sweepers.");
		Def.DefaultLaps = 3;
		Def.RecommendedWeather = EApexWeatherCondition::Clear;
		Def.DefaultTrackTempC = 39.0f;
		Def.ControlPoints = {
			FVector(0.0f, 0.0f, 0.0f),
			FVector(34000.0f, 0.0f, 0.0f),
			FVector(62000.0f, 0.0f, 0.0f),
			FVector(68000.0f, 6000.0f, 0.0f),
			FVector(58000.0f, 14500.0f, 50.0f),
			FVector(34000.0f, 18000.0f, 100.0f),
			FVector(12000.0f, 22000.0f, 60.0f),
			FVector(-12000.0f, 20000.0f, 0.0f),
			FVector(-22000.0f, 10000.0f, 0.0f),
			FVector(-14000.0f, 1200.0f, 0.0f)
		};
		break;

	case EApexCircuitId::ArdennesSpa:
		Def.DisplayName = TEXT("Ardennes Forest Circuit");
		Def.CountryCode = TEXT("BEL");
		Def.Description = TEXT("Flowing forest rollercoaster with steep compression climbs and unpredictable rain.");
		Def.DefaultLaps = 3;
		Def.RecommendedWeather = EApexWeatherCondition::LightRain;
		Def.DefaultTrackTempC = 20.0f;
		Def.ControlPoints = {
			FVector(0.0f, 0.0f, 0.0f),
			FVector(20000.0f, 0.0f, -150.0f),
			FVector(36000.0f, 4000.0f, 650.0f),
			FVector(56000.0f, 1000.0f, 900.0f),
			FVector(69000.0f, 11000.0f, 700.0f),
			FVector(56000.0f, 26000.0f, 420.0f),
			FVector(32000.0f, 29000.0f, 250.0f),
			FVector(12000.0f, 22000.0f, 120.0f),
			FVector(-9000.0f, 18000.0f, 40.0f),
			FVector(-15000.0f, 6500.0f, 0.0f)
		};
		break;

	case EApexCircuitId::SuzukaFigure:
		Def.DisplayName = TEXT("Suzuka Figure-S");
		Def.CountryCode = TEXT("JPN");
		Def.Description = TEXT("Technical rhythm circuit famous for flowing S-curves and high-commitment sweepers.");
		Def.DefaultLaps = 3;
		Def.RecommendedWeather = EApexWeatherCondition::Overcast;
		Def.DefaultTrackTempC = 28.0f;
		Def.ControlPoints = {
			FVector(0.0f, 0.0f, 0.0f),
			FVector(26000.0f, 0.0f, 0.0f),
			FVector(42000.0f, 4500.0f, 120.0f),
			FVector(47000.0f, 12500.0f, 200.0f),
			FVector(39000.0f, 17000.0f, 150.0f),
			FVector(33000.0f, 26000.0f, 100.0f),
			FVector(16000.0f, 29500.0f, 250.0f),
			FVector(-4000.0f, 22500.0f, 180.0f),
			FVector(-16000.0f, 12500.0f, 60.0f),
			FVector(-12000.0f, 2500.0f, 0.0f)
		};
		break;

	case EApexCircuitId::YasMarinaHarbour:
		Def.DisplayName = TEXT("Yas Harbour Twilight");
		Def.CountryCode = TEXT("UAE");
		Def.Description = TEXT("Modern twilight marina layout combining a long back straight with stadium hairpins.");
		Def.DefaultLaps = 3;
		Def.RecommendedWeather = EApexWeatherCondition::Clear;
		Def.DefaultTrackTempC = 30.0f;
		Def.ControlPoints = {
			FVector(0.0f, 0.0f, 0.0f),
			FVector(22000.0f, 0.0f, 0.0f),
			FVector(36000.0f, 7000.0f, 0.0f),
			FVector(52000.0f, 7000.0f, 0.0f),
			FVector(57000.0f, 17000.0f, 0.0f),
			FVector(42000.0f, 23000.0f, 0.0f),
			FVector(24000.0f, 21000.0f, 0.0f),
			FVector(11000.0f, 26000.0f, 0.0f),
			FVector(-6000.0f, 20000.0f, 0.0f),
			FVector(-11000.0f, 7500.0f, 0.0f)
		};
		break;
	}

	return Def;
}

bool UApexCircuitCatalog::ParseCircuitId(const FString& Name, EApexCircuitId& OutCircuitId)
{
	if (Name.Equals(TEXT("Silverhurst"), ESearchCase::IgnoreCase)) { OutCircuitId = EApexCircuitId::Silverhurst; return true; }
	if (Name.Equals(TEXT("MonteRiviera"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("Monaco"), ESearchCase::IgnoreCase)) { OutCircuitId = EApexCircuitId::MonteRiviera; return true; }
	if (Name.Equals(TEXT("MonzaAutodromo"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("Monza"), ESearchCase::IgnoreCase)) { OutCircuitId = EApexCircuitId::MonzaAutodromo; return true; }
	if (Name.Equals(TEXT("ArdennesSpa"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("Spa"), ESearchCase::IgnoreCase)) { OutCircuitId = EApexCircuitId::ArdennesSpa; return true; }
	if (Name.Equals(TEXT("SuzukaFigure"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("Suzuka"), ESearchCase::IgnoreCase)) { OutCircuitId = EApexCircuitId::SuzukaFigure; return true; }
	if (Name.Equals(TEXT("YasMarinaHarbour"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("YasMarina"), ESearchCase::IgnoreCase)) { OutCircuitId = EApexCircuitId::YasMarinaHarbour; return true; }
	return false;
}
