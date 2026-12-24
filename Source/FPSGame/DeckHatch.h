#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "DeckHatch.generated.h"

class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;

/**
 * Deck hatch test interactable: hold interaction to open/close the grate lid.
 * Lid pivots on its back edge; Tick lerps toward the target angle.
 */
UCLASS()
class FPSGAME_API ADeckHatch : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	ADeckHatch();

	virtual void Tick(float DeltaSeconds) override;

	// IInteractable
	virtual FText GetInteractionPrompt() const override;
	virtual float GetInteractionDuration() const override { return HoldSeconds; }
	virtual void OnInteractionCompleted(AActor* Interactor) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Hatch")
	UMaterialInterface* WoodMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Hatch")
	UMaterialInterface* GrateMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Hatch")
	float HoldSeconds = 1.4f;

	UPROPERTY(BlueprintReadOnly, Category = "Ship|Hatch")
	bool bIsOpen = false;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Hatch")
	USceneComponent* Root;

	/** Hinge pivot at the back edge of the lid (rotation X opens upward). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Hatch")
	USceneComponent* LidPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Hatch")
	UStaticMeshComponent* LidMesh;

private:
	float CurrentAngle = 0.f;
	float TargetAngle = 0.f;
};
