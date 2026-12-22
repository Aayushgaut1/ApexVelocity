#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Networking/ApexNetworkTypes.h"
#include "ApexMultiplayerLobbyWidget.generated.h"

class AApexGameStateBase;
class UButton;
class UEditableTextBox;
class UTextBlock;
class UVerticalBox;

/**
 * Pure C++/UMG Formula broadcast multiplayer lobby overlay.
 * Supports hosting LAN/online sessions, searching sessions, direct dedicated-server IP join,
 * team livery selection, ready status toggle, live driver roster, and host race launch.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API UApexMultiplayerLobbyWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Rebuilds the live roster table and session status from GameState and UApexSessionSubsystem. */
	UFUNCTION(BlueprintCallable, Category = "Apex|Lobby")
	void RefreshLobbyState(const AApexGameStateBase* GS);

	UFUNCTION(BlueprintPure, Category = "Apex|Lobby")
	int32 GetRosterRowCount() const { return CachedRosterRowCount; }

	UFUNCTION(BlueprintPure, Category = "Apex|Lobby")
	FString GetStatusText() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

private:
	void BuildWidgetTree();

	UFUNCTION()
	void HandleHostClicked();

	UFUNCTION()
	void HandleFindClicked();

	UFUNCTION()
	void HandleJoinIPClicked();

	UFUNCTION()
	void HandleReadyClicked();

	UFUNCTION()
	void HandleTeamClicked();

	UFUNCTION()
	void HandleStartRaceClicked();

	UFUNCTION()
	void HandleCloseClicked();

	UFUNCTION()
	void HandleSessionStateChanged(EApexSessionState NewState);

	UFUNCTION()
	void HandleSearchComplete(const TArray<FApexSessionSearchEntry>& Results);

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SessionStatusText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HeaderSubtitleText;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> RosterListBox;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> SearchResultsBox;

	UPROPERTY(Transient)
	TObjectPtr<UEditableTextBox> ServerAddressInput;

	UPROPERTY(Transient)
	TObjectPtr<UButton> HostButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> FindButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> JoinIPButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> ReadyButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> TeamButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> StartRaceButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> CloseButton;

	int32 CachedRosterRowCount = 0;
	bool bLocalReady = false;
	int32 LocalTeamIndex = 0;
};
