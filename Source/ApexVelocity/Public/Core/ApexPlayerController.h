#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Racing/ApexRaceTypes.h"
#include "ApexPlayerController.generated.h"

class UApexMultiplayerLobbyWidget;
class UApexRaceHUDWidget;
class UApexRaceResultsWidget;
class UInputMappingContext;

/**
 * Base player controller for Apex Velocity supporting Enhanced Input contexts,
 * Formula broadcast race HUD, steward alert banners, and post-race results UI.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API AApexPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AApexPlayerController();

	UFUNCTION(BlueprintCallable, Category = "Apex|UI")
	void ShowRaceResultsUI();

	UFUNCTION(BlueprintCallable, Category = "Apex|UI")
	void HideRaceResultsUI();

	UFUNCTION(BlueprintCallable, Category = "Apex|Race")
	void RequestRestartRace();

	UFUNCTION(BlueprintCallable, Category = "Apex|Lobby")
	void ToggleMultiplayerLobby();

	UFUNCTION(BlueprintCallable, Category = "Apex|Lobby")
	void ShowMultiplayerLobby();

	UFUNCTION(BlueprintCallable, Category = "Apex|Lobby")
	void HideMultiplayerLobby();

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Apex|Multiplayer")
	void ServerSetLobbyReady(bool bReady);

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Apex|Multiplayer")
	void ServerSelectTeamLivery(int32 TeamIndex);

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Apex|Multiplayer")
	void ServerRequestStartMultiplayerRace();

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Apex|Multiplayer")
	void ServerRequestRestartRace();

	UFUNCTION(BlueprintPure, Category = "Apex|UI")
	UApexRaceHUDWidget* GetRaceHUDWidget() const { return RaceHUDWidget; }

	UFUNCTION(BlueprintPure, Category = "Apex|UI")
	UApexRaceResultsWidget* GetRaceResultsWidget() const { return RaceResultsWidget; }

	UFUNCTION(BlueprintPure, Category = "Apex|UI")
	UApexMultiplayerLobbyWidget* GetMultiplayerLobbyWidget() const { return LobbyWidget; }

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void InitPlayerState() override;
	virtual void OnRep_PlayerState() override;

	/** Default Enhanced Input mapping context applied on local player startup. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultInputMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|UI")
	TSubclassOf<UApexRaceHUDWidget> RaceHUDWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|UI")
	TSubclassOf<UApexRaceResultsWidget> RaceResultsWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Apex|UI")
	TSubclassOf<UApexMultiplayerLobbyWidget> LobbyWidgetClass;

private:
	void InitializeRaceUI();
	void BindPlayerStateEvents();

	UFUNCTION()
	void HandleRacePhaseChanged(EApexRacePhase NewPhase);

	UFUNCTION()
	void HandleLobbyPlayersUpdated();

	UFUNCTION()
	void HandleStewardAlert(const FApexPenaltyRecord& LatestPenalty, int32 TotalWarnings);

	UPROPERTY(Transient)
	TObjectPtr<UApexRaceHUDWidget> RaceHUDWidget;

	UPROPERTY(Transient)
	TObjectPtr<UApexRaceResultsWidget> RaceResultsWidget;

	UPROPERTY(Transient)
	TObjectPtr<UApexMultiplayerLobbyWidget> LobbyWidget;
};
