#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ApexRaceResultsWidget.generated.h"

class AApexGameStateBase;
class UButton;
class UTextBlock;
class UVerticalBox;

/**
 * Post-race Formula classification screen displaying final positions, lap counts,
 * best laps, applied time penalties, effective finish times, and gaps, with race restart.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API UApexRaceResultsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Rebuilds all classification rows from the current GameState standings. */
	UFUNCTION(BlueprintCallable, Category = "Apex|UI")
	void RefreshClassification(const AApexGameStateBase* GameState);

	UFUNCTION(BlueprintPure, Category = "Apex|UI")
	int32 GetClassificationRowCount() const;

	UFUNCTION(BlueprintPure, Category = "Apex|UI")
	FString GetHeaderSubtitleText() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

private:
	void BuildWidgetTree();

	UFUNCTION()
	void HandleRestartRaceClicked();

	UFUNCTION()
	void HandleCloseOverlayClicked();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SubtitleText;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> ResultsRowsBox;

	UPROPERTY(Transient)
	TObjectPtr<UButton> RestartButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> CloseButton;
};
