#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractionComponent.generated.h"

class UCameraComponent;
class UCharacterStateComponent;
class IInteractable;

/**
 * First-person interaction driver (attach to the player pawn):
 * center-screen trace, hold-to-complete progress scaled by SkillLevel.
 * Exposes CurrentTarget / InteractionProgress / CurrentPrompt for HUD or tactile UI.
 */
UCLASS(ClassGroup = (Interaction), meta = (BlueprintSpawnableComponent))
class FPSGAME_API UInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInteractionComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Called by the owner pawn on interact key press/release (legacy or Enhanced Input). */
	void StartHold();
	void StopHold();

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	AActor* CurrentTarget = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	float InteractionProgress = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	FText CurrentPrompt;

	/** Trace distance in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	float InteractRange = 350.f;

	/** Character skill multiplier: progress seconds = Duration / SkillLevel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction", meta = (ClampMin = "0.1"))
	float SkillLevel = 1.0f;

	/** Draw the trace ray for debugging (editor/PIE only effect). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	bool bDebugTrace = false;

private:
	void UpdateTarget();
	void ResetProgress(bool bNotifyCancel);
	AActor* GetOwnerActor() const;

	UPROPERTY()
	UCameraComponent* CachedCamera = nullptr;

	UPROPERTY()
	UCharacterStateComponent* CachedState = nullptr;

	IInteractable* CurrentInteractable = nullptr;
	bool bHolding = false;
};
