#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StormDirector.generated.h"

class ABreachRepairPoint;
class ACannonActor;
class AHoldFloodSystem;
class ANavigatorHenrik;
class AShipBracePoint;
class AShipRoot;
class USceneComponent;

/** Finale outcome (Docs/StormEndings_RU.md): founder or one of three endings. */
UENUM(BlueprintType)
enum class EStormOutcome : uint8
{
	NotOver,
	Foundered,
	EndingA,
	EndingB,
	EndingC
};

/**
 * Final storm director (Salt & Oak vertical slice), compressed for the prototype:
 *   Phase 0 calm -> 1 onset (накат) -> 2 peak (пик) -> 3 exit (выход из фронта) -> 4 over.
 * Drives storm intensity on FloodSystem + ShipRoot, fires the scripted anchor failures
 * (old seam bursts, mast bandage snaps, cannon stopper snaps, Henrik's wound reopens unless
 * the lazaret was shored), then picks ending A/B/C from the accumulated choices.
 */
UCLASS()
class FPSGAME_API AStormDirector : public AActor
{
	GENERATED_BODY()

public:
	AStormDirector();

	virtual void Tick(float DeltaSeconds) override;

	/** Start the storm immediately (also called automatically after StartDelay). */
	UFUNCTION(BlueprintCallable, Category = "Storm")
	void StartStorm();

	/** Jump to the next phase, firing any pending events of the current one first. */
	UFUNCTION(BlueprintCallable, Category = "Storm")
	void AdvancePhase();

	/** 0 calm, 1 onset, 2 peak, 3 exit, 4 over. */
	UPROPERTY(BlueprintReadOnly, Category = "Storm")
	int32 Phase = 0;

	/** 0..1 mirrored onto AHoldFloodSystem and AShipRoot. */
	UPROPERTY(BlueprintReadOnly, Category = "Storm")
	float StormIntensity = 0.45f;

	UPROPERTY(BlueprintReadOnly, Category = "Storm")
	float PhaseProgress = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Storm")
	EStormOutcome Outcome = EStormOutcome::NotOver;

	UPROPERTY(BlueprintReadOnly, Category = "Storm")
	FText EndingTitle;

	UPROPERTY(BlueprintReadOnly, Category = "Storm")
	FText EndingBody;

	/** Short-lived caption text (phase change / storm event), drawn by FPSHUD. */
	UPROPERTY(BlueprintReadOnly, Category = "Storm")
	FString BannerText;

	UPROPERTY(BlueprintReadOnly, Category = "Storm")
	float BannerTimeLeft = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Storm")
	float BannerDuration = 5.f;

	// Prototype-compressed timing: 20 s calm + 45 s onset + 75 s peak + 45 s exit.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Storm|Timing")
	bool bAutoStart = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Storm|Timing")
	float StartDelay = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Storm|Timing")
	float OnsetDuration = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Storm|Timing")
	float PeakDuration = 75.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Storm|Timing")
	float ExitDuration = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Storm|Timing")
	float CalmIntensity = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Storm|Timing")
	float AfterStormIntensity = 0.12f;

	// Scene wiring (set in build_deck_test_scene.py).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Storm|Refs")
	AHoldFloodSystem* FloodSystem;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Storm|Refs")
	AShipRoot* ShipRootRef;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Storm|Refs")
	ABreachRepairPoint* StormBreach;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Storm|Refs")
	ACannonActor* Cannon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Storm|Refs")
	ANavigatorHenrik* Henrik;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Storm|Refs")
	AShipBracePoint* RiggingBrace;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Storm|Refs")
	AShipBracePoint* LazaretBrace;

	UFUNCTION(BlueprintPure, Category = "Storm")
	FText GetPhaseName() const;

	UFUNCTION(BlueprintPure, Category = "Storm")
	bool IsStormOver() const { return Phase >= 4; }

	UFUNCTION(BlueprintPure, Category = "Storm")
	bool IsLazaretReinforced() const;

	UFUNCTION(BlueprintPure, Category = "Storm")
	bool IsRiggingSecured() const;

protected:
	virtual void BeginPlay() override;

private:
	void EnterPhase(int32 NewPhase);
	void TickPhaseEvents(int32 InPhase, float InProgress);
	void EvaluateEnding();
	void SetBanner(const FString& Text, float Seconds);
	void ApplyIntensity(float NewIntensity);

	float PhaseElapsed = 0.f;
	bool bBreachOpened = false;
	bool bRiggingSnapped = false;
	bool bCannonSnapped = false;
	bool bHenrikEventDone = false;
};
