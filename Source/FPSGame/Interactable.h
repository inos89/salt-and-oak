#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Interactable.generated.h"

/**
 * Anything the first-person interaction component can use (hatches, cannons, tools...).
 * Implement in C++ actors (later: ACannonActor) - plain virtuals for the v1 framework.
 */
UINTERFACE(MinimalAPI, BlueprintType)
class UInteractable : public UInterface
{
	GENERATED_BODY()
};

class FPSGAME_API IInteractable
{
	GENERATED_BODY()

public:
	/** Prompt shown to the player, e.g. "Открыть люк". Re-evaluated while targeted. */
	virtual FText GetInteractionPrompt() const { return FText::GetEmpty(); }

	/** Seconds the player must hold interact. <= 0 means instant. */
	virtual float GetInteractionDuration() const { return 0.f; }

	virtual bool CanInteract(AActor* Interactor) const { return Interactor != nullptr; }

	virtual void OnInteractionStarted(AActor* Interactor) {}
	virtual void OnInteractionCompleted(AActor* Interactor) {}
	virtual void OnInteractionCancelled(AActor* Interactor) {}
};
