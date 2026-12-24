#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "GalleyPrepTable.generated.h"

class USceneComponent;
class UKitchenPrepComponent;

/**
 * Galley cutting board: the interact key (E) starts the prep mini-game on the first
 * UKitchenPrepComponent found on the actor itself or on the interactor (the player
 * character owns the single prep state), a second press cancels it.
 */
UCLASS()
class FPSGAME_API AGalleyPrepTable : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AGalleyPrepTable();

	// IInteractable
	virtual FText GetInteractionPrompt() const override;
	virtual float GetInteractionDuration() const override { return 0.f; }
	virtual bool CanInteract(AActor* Interactor) const override;
	virtual void OnInteractionCompleted(AActor* Interactor) override;

	/** Cut work needed to finish the ingredient. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Galley|Prep", meta = (ClampMin = "1.0"))
	float RequiredCutWork = 10.f;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Galley|Prep")
	USceneComponent* Root;
};
