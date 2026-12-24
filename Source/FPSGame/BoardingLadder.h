#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "BoardingLadder.generated.h"

class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;

/**
 * Ship's boarding rope ladder (штормтрап): hangs over the rail from the deck down into the sea.
 * A swimmer who reached the hull can grab it and climb back aboard (interact -> steps onto deck).
 */
UCLASS()
class FPSGAME_API ABoardingLadder : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	ABoardingLadder();

	// IInteractable
	virtual FText GetInteractionPrompt() const override { return FText::FromString(TEXT("Подняться по штормтрапу на палубу")); }
	virtual float GetInteractionDuration() const override { return ClimbSeconds; }
	virtual bool CanInteract(AActor* Interactor) const override;
	virtual void OnInteractionCompleted(AActor* Interactor) override;

	/** Length of the ladder hanging below the actor origin (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Ladder")
	float LadderLength = 860.f;

	/** Distance between rungs (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Ladder")
	float RungSpacing = 36.f;

	/** Width between the two side ropes (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Ladder")
	float LadderWidth = 58.f;

	/** Seconds of holding interact to climb aboard. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Ladder")
	float ClimbSeconds = 1.3f;

	/** Where the climber steps off, relative to the actor (deck side of the rail). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Ladder")
	FVector BoardOffset = FVector(0.f, -140.f, 112.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Ladder")
	UMaterialInterface* RopeMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Ladder")
	UMaterialInterface* WoodMaterial;

	UFUNCTION(BlueprintPure, Category = "Survival|Ladder")
	FVector GetBoardLocation() const;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Survival|Ladder", meta = (AllowPrivateAccess = "true"))
	USceneComponent* Root;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> RungMeshes;
};
