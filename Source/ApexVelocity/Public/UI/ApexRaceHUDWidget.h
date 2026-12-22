#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Racing/ApexRaceTypes.h"
#include "ApexRaceHUDWidget.generated.h"

class AApexGameStateBase;
class UApexTrackMinimapWidget;
class UBorder;
class UHorizontalBox;
class UProgressBar;
class UTextBlock;
class UVerticalBox;

/**
 * Formula-style broadcast HUD displaying start gantry lights, live position,
 * lap/sector timing, track-limit steward alerts, live standings, and vehicle telemetry.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API UApexRaceHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Triggers a transient steward alert banner on the HUD. */
	UFUNCTION(BlueprintCallable, Category = "Apex|UI")
	void ShowStewardAlert(const FString& Message, bool bIsTimePenalty);

	/** Forces an immediate UI refresh from the active PlayerController, Vehicle, and GameState. */
	UFUNCTION(BlueprintCallable, Category = "Apex|UI")
	void RefreshHUDData(float DeltaTime = 0.0f);

	UFUNCTION(BlueprintPure, Category = "Apex|UI")
	FString GetDisplayedPositionText() const;

	UFUNCTION(BlueprintPure, Category = "Apex|UI")
	FString GetDisplayedLapText() const;

	UFUNCTION(BlueprintPure, Category = "Apex|UI")
	FString GetDisplayedSpeedText() const;

	UFUNCTION(BlueprintPure, Category = "Apex|UI")
	UApexTrackMinimapWidget* GetTrackMinimap() const { return TrackMinimap; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void BuildWidgetTree();
	void UpdateCountdownDisplay(const AApexGameStateBase* GS, float DeltaTime);
	void UpdateTimingAndStandings(const AApexGameStateBase* GS);
	void UpdateVehicleTelemetry();

	UPROPERTY(Transient)
	TObjectPtr<UBorder> GantryPanel;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> LightPods;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> GantryStatusText;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> StewardAlertBanner;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StewardAlertText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PositionText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> LapCounterText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CurrentLapTimeText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> LapValidityText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BestLastLapText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PenaltySummaryText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StandingsListText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SpeedText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> GearText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> RPMText;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> RPMBar;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> ThrottleBar;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> BrakeBar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> AssistsDRSText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> GForceText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TirePitText;

	UPROPERTY(Transient)
	TObjectPtr<UApexTrackMinimapWidget> TrackMinimap;

	float StewardBannerTimer = 0.0f;
	float LightsOutBannerTimer = 0.0f;
	EApexRacePhase CachedRacePhase = EApexRacePhase::WaitingToStart;
};
