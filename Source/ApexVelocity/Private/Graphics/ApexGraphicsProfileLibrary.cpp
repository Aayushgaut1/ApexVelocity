#include "Graphics/ApexGraphicsProfileLibrary.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Graphics/ApexSkidMarkComponent.h"
#include "Graphics/ApexWeatherManager.h"
#include "HAL/IConsoleManager.h"

EApexGraphicsQualityPreset UApexGraphicsProfileLibrary::CurrentQualityPreset = EApexGraphicsQualityPreset::High;

namespace
{
	void SetCVarInt(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			CVar->Set(Value, ECVF_SetByCode);
		}
	}

	void SetCVarFloat(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			CVar->Set(Value, ECVF_SetByCode);
		}
	}

	int32 GetCVarInt(const TCHAR* Name, int32 Fallback)
	{
		if (const IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			return CVar->GetInt();
		}
		return Fallback;
	}

	float GetCVarFloat(const TCHAR* Name, float Fallback)
	{
		if (const IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			return CVar->GetFloat();
		}
		return Fallback;
	}
}

void UApexGraphicsProfileLibrary::ApplyGraphicsQualityPreset(const UObject* WorldContextObject, EApexGraphicsQualityPreset Preset)
{
	CurrentQualityPreset = Preset;

	// Always keep Software Lumen GI + sharp TSR enabled on RTX 4060 8 GB VRAM profile
	SetCVarInt(TEXT("r.Lumen.HardwareRayTracing"), 0);
	SetCVarInt(TEXT("r.DynamicGlobalIlluminationMethod"), 1);
	SetCVarInt(TEXT("r.ReflectionMethod"), 1);
	SetCVarInt(TEXT("r.AntiAliasingMethod"), 4);

	// Crisp native pixels & clean temporal stability (eliminates shimmering/pixelation)
	SetCVarFloat(TEXT("r.TSR.History.ScreenPercentage"), 100.0f);
	SetCVarInt(TEXT("r.TSR.RejectionAntiAliasingQuality"), 2);
	SetCVarInt(TEXT("r.TSR.ShadingRejection.Flickering"), 1);
	SetCVarInt(TEXT("r.PostProcessAAQuality"), 4);
	SetCVarFloat(TEXT("r.Tonemapper.Sharpen"), 0.42f);
	SetCVarInt(TEXT("r.MotionBlurQuality"), 1);
	SetCVarFloat(TEXT("r.MotionBlur.Amount"), 0.025f);

	// Smooth frame pacing & huge FPS win on RTX 4060 Laptop without losing visual crispness
	SetCVarInt(TEXT("r.VolumetricCloud"), 0);
	SetCVarInt(TEXT("r.Shadow.Virtual.MaxPhysicalPages"), 1024);
	SetCVarFloat(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), 0.5f);
	SetCVarFloat(TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"), 1.0f);

	switch (Preset)
	{
	case EApexGraphicsQualityPreset::Medium:
		SetCVarInt(TEXT("r.Streaming.PoolSize"), 2048);
		SetCVarFloat(TEXT("r.ScreenPercentage"), 90.0f);
		SetCVarInt(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"), 16);
		SetCVarInt(TEXT("r.LumenScene.Radiosity.ProbeSpacing"), 8);
		SetCVarInt(TEXT("r.Lumen.Reflections.DownsampleFactor"), 2);
		SetCVarInt(TEXT("sg.GlobalIlluminationQuality"), 1);
		SetCVarInt(TEXT("sg.ReflectionQuality"), 1);
		SetCVarInt(TEXT("sg.ShadowQuality"), 2);
		SetCVarInt(TEXT("sg.EffectsQuality"), 1);
		break;

	case EApexGraphicsQualityPreset::High:
	default:
		SetCVarInt(TEXT("r.Streaming.PoolSize"), 2560);
		SetCVarFloat(TEXT("r.ScreenPercentage"), 100.0f);
		SetCVarInt(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"), 16);
		SetCVarInt(TEXT("r.LumenScene.Radiosity.ProbeSpacing"), 8);
		SetCVarInt(TEXT("r.Lumen.Reflections.DownsampleFactor"), 2);
		SetCVarInt(TEXT("sg.GlobalIlluminationQuality"), 2);
		SetCVarInt(TEXT("sg.ReflectionQuality"), 2);
		SetCVarInt(TEXT("sg.ShadowQuality"), 2);
		SetCVarInt(TEXT("sg.EffectsQuality"), 2);
		break;

	case EApexGraphicsQualityPreset::ApexUltra:
		SetCVarInt(TEXT("r.Streaming.PoolSize"), 3072);
		SetCVarFloat(TEXT("r.ScreenPercentage"), 100.0f);
		SetCVarInt(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"), 8);
		SetCVarInt(TEXT("r.LumenScene.Radiosity.ProbeSpacing"), 4);
		SetCVarInt(TEXT("r.Lumen.Reflections.DownsampleFactor"), 1);
		SetCVarInt(TEXT("sg.GlobalIlluminationQuality"), 3);
		SetCVarInt(TEXT("sg.ReflectionQuality"), 3);
		SetCVarInt(TEXT("sg.ShadowQuality"), 3);
		SetCVarInt(TEXT("sg.EffectsQuality"), 3);
		break;
	}
}

FApexGraphicsPerformanceSnapshot UApexGraphicsProfileLibrary::GetGraphicsPerformanceSnapshot(const UObject* WorldContextObject)
{
	FApexGraphicsPerformanceSnapshot Snapshot;
	Snapshot.QualityPreset = CurrentQualityPreset;
	Snapshot.StreamingPoolSizeMB = GetCVarInt(TEXT("r.Streaming.PoolSize"), 3072);
	Snapshot.ScreenPercentage = GetCVarFloat(TEXT("r.ScreenPercentage"), 100.0f);
	Snapshot.bSoftwareLumenEnabled = (GetCVarInt(TEXT("r.DynamicGlobalIlluminationMethod"), 1) == 1) && (GetCVarInt(TEXT("r.Lumen.HardwareRayTracing"), 0) == 0);
	Snapshot.bVirtualShadowMapsEnabled = (GetCVarInt(TEXT("r.Shadow.Virtual.Enable"), 1) != 0);
	Snapshot.bNaniteEnabled = (GetCVarInt(TEXT("r.Nanite"), 1) != 0);
	Snapshot.bTSREnabled = (GetCVarInt(TEXT("r.AntiAliasingMethod"), 4) == 4);

	if (const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr)
	{
		for (TActorIterator<AApexWeatherManager> It(const_cast<UWorld*>(World)); It; ++It)
		{
			Snapshot.ActiveWetness = It->GetCurrentWetness();
			break;
		}
		for (TActorIterator<AActor> It(const_cast<UWorld*>(World)); It; ++It)
		{
			if (const UApexSkidMarkComponent* SkidComp = It->FindComponentByClass<UApexSkidMarkComponent>())
			{
				Snapshot.ActiveSkidMarkQuads += SkidComp->GetActiveSkidQuadCount();
			}
		}
	}

	return Snapshot;
}
