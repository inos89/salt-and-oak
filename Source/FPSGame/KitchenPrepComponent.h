#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KitchenPrepComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPrepProgressChanged, float, NormalizedProgress);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPrepFinished, bool, bSpoiledOrRuined);

UENUM(BlueprintType)
enum class EPrepItemState : uint8
{
	Idle,
	Cutting,
	Slipping,
	Ruined,
	Done
};

/**
 * Diegetic galley prep mechanic (Salt & Oak):
 * - Ship roll/pitch (from AShipRoot / StormDirector) pushes the ingredient across the board.
 * - Holding "steady" (left hand / brace input) dampens slip; cutting advances progress.
 * - No numeric HUD required: drive diegetic feedback (hand pose, board tilt, audio) from delegates.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class FPSGAME_API UKitchenPrepComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKitchenPrepComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Galley|Prep")
	void StartPrep(float RequiredCutWork = 10.f);

	UFUNCTION(BlueprintCallable, Category = "Galley|Prep")
	void CancelPrep();

	/** Call while the player holds the off-hand brace / steady button. */
	UFUNCTION(BlueprintCallable, Category = "Galley|Prep")
	void SetBracing(bool bNewBracing);

	/** Call with cut stroke impulse (e.g., mouse swing delta or LMB hold). */
	UFUNCTION(BlueprintCallable, Category = "Galley|Prep")
	void ApplyCutStroke(float Impulse);

	/** Feed current ship tilt in degrees (roll = X/side, pitch = Y/fore-aft). */
	UFUNCTION(BlueprintCallable, Category = "Galley|Prep")
	void SetShipTiltDeg(float RollDeg, float PitchDeg);

	UFUNCTION(BlueprintPure, Category = "Galley|Prep")
	float GetProgressNormalized() const { return RequiredWork > 0.f ? FMath::Clamp(CutProgress / RequiredWork, 0.f, 1.f) : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Galley|Prep")
	FVector2D GetItemOffsetOnBoard() const { return ItemOffset; }

	UFUNCTION(BlueprintPure, Category = "Galley|Prep")
	EPrepItemState GetState() const { return State; }

	UPROPERTY(BlueprintAssignable, Category = "Galley|Prep")
	FOnPrepProgressChanged OnPrepProgressChanged;

	UPROPERTY(BlueprintAssignable, Category = "Galley|Prep")
	FOnPrepFinished OnPrepFinished;

protected:
	/** Board half-size in cm before ingredient slides off. */
	UPROPERTY(EditAnywhere, Category = "Galley|Prep")
	float BoardRadiusCm = 24.f;

	/** Tilt threshold (deg) above which unbraced ingredients start sliding. At 1.5 deg a normal swell (AShipRoot up to ~6 deg) moves the ingredient. */
	UPROPERTY(EditAnywhere, Category = "Galley|Prep")
	float SlipThresholdDeg = 1.5f;

	/** Slide acceleration per degree of excess tilt (cm/s^2). 28 gives ~4-5 s to cross a 24 cm board at 4 deg of heel without bracing. */
	UPROPERTY(EditAnywhere, Category = "Galley|Prep")
	float SlipAccelPerDeg = 28.f;

	/** Brace factor: how much holding with the off-hand reduces slip (0..1). 0.85 keeps the ingredient near the board centre under a storm roll. */
	UPROPERTY(EditAnywhere, Category = "Galley|Prep")
	float BraceDamping = 0.85f;

	/** Penalty to cut progress if the item slips off the board. */
	UPROPERTY(EditAnywhere, Category = "Galley|Prep")
	float SlipProgressPenalty = 1.5f;

private:
	EPrepItemState State = EPrepItemState::Idle;
	float RequiredWork = 10.f;
	float CutProgress = 0.f;
	float ShipRollDeg = 0.f;
	float ShipPitchDeg = 0.f;
	bool bIsBracing = false;

	FVector2D ItemOffset = FVector2D::ZeroVector;
	FVector2D ItemVelocity = FVector2D::ZeroVector;
};
