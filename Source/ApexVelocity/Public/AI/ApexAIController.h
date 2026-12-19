#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "AI/ApexAITypes.h"
#include "ApexAIController.generated.h"

class AApexFormulaVehicle;
class AApexTrackManager;
class AApexTrackSpline;
class UApexRacingLineSolver;
class UApexVehicleMovementComponent;

/**
 * AI racing driver controller for Apex Formula vehicles.
 * Executes spline-based optimal racing line tracking, braking-zone anticipation,
 * trail-braking, wheel-to-wheel overtaking/defending, DRS activation, and difficulty scaling.
 */
UCLASS(Blueprintable)
class APEXVELOCITY_API AApexAIController : public AAIController
{
	GENERATED_BODY()

public:
	AApexAIController();

	virtual void Tick(float DeltaSeconds) override;

	/** Sets the AI driver skill tier and updates internal performance/racecraft config. */
	UFUNCTION(BlueprintCallable, Category = "Apex|AI")
	void SetDifficulty(EApexAIDifficulty NewDifficulty);

	UFUNCTION(BlueprintPure, Category = "Apex|AI")
	EApexAIDifficulty GetDifficulty() const { return Difficulty; }

	/** Applies an explicit custom difficulty configuration for fine-grained tuning or tests. */
	UFUNCTION(BlueprintCallable, Category = "Apex|AI")
	void SetCustomDifficultyConfig(const FApexAIDifficultyConfig& InConfig);

	UFUNCTION(BlueprintPure, Category = "Apex|AI")
	const FApexAIDifficultyConfig& GetDifficultyConfig() const { return DifficultyConfig; }

	/** Sets the AI driver display name on its AApexPlayerState. */
	UFUNCTION(BlueprintCallable, Category = "Apex|AI")
	void SetAIDriverName(const FString& NewDriverName);

	/** Resets AI lateral smoothing, steering filters, and recovery state (e.g. on race restart). */
	UFUNCTION(BlueprintCallable, Category = "Apex|AI")
	void ResetAIState();

	/** Computes and returns the latest AI driving command without necessarily waiting for Tick. */
	UFUNCTION(BlueprintCallable, Category = "Apex|AI")
	FApexAIDrivingCommand ComputeDrivingCommand(float DeltaSeconds);

	UFUNCTION(BlueprintPure, Category = "Apex|AI")
	const FApexAIDrivingCommand& GetLastCommand() const { return LastCommand; }

	UFUNCTION(BlueprintPure, Category = "Apex|AI")
	EApexAIBehaviorState GetCurrentBehaviorState() const { return LastCommand.BehaviorState; }

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|AI")
	EApexAIDifficulty Difficulty = EApexAIDifficulty::Pro;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apex|AI")
	FApexAIDifficultyConfig DifficultyConfig;

private:
	void EnsureCircuitReferences();
	void ApplyDifficultyAssists();
	void EvaluateTrafficAndRacecraft(
		float SelfDistanceCm,
		float SelfLateralCm,
		float SelfSpeedKMH,
		float UpcomingCurvature,
		float& OutDesiredExtraLateralCm,
		float& OutTrafficSpeedCapKMH,
		EApexAIBehaviorState& OutBehaviorState) const;
	void RecoverStuckVehicle();

	UPROPERTY(Transient)
	TObjectPtr<AApexTrackManager> TrackManager;

	UPROPERTY(Transient)
	TObjectPtr<AApexTrackSpline> TrackSpline;

	UPROPERTY(Transient)
	TObjectPtr<UApexRacingLineSolver> RacingLineSolver;

	FString PendingDriverName;
	FApexAIDrivingCommand LastCommand;
	float SmoothedExtraLateralCm = 0.0f;
	float SmoothedSteer = 0.0f;
	float StuckTimerSeconds = 0.0f;
};
