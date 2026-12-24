#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "LazaretDoor.generated.h"

class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;

/**
 * Jammed lazaret door (swollen frame, rotted bolt):
 * stage 0 - work the jamb with an axe (door rattles ajar), stage 1 - pull the door open.
 * Hinge pivot on the door edge; panel swings outward toward the player.
 */
UCLASS()
class FPSGAME_API ALazaretDoor : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	ALazaretDoor();

	virtual void Tick(float DeltaSeconds) override;

	// IInteractable
	virtual FText GetInteractionPrompt() const override;
	virtual float GetInteractionDuration() const override;
	virtual bool CanInteract(AActor* Interactor) const override { return RepairStage < 2; }
	virtual void OnInteractionCompleted(AActor* Interactor) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lazaret|Door")
	UMaterialInterface* WoodMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lazaret|Door")
	UMaterialInterface* IronMaterial;

	UPROPERTY(BlueprintReadOnly, Category = "Lazaret|Door")
	int32 RepairStage = 0;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lazaret|Door")
	USceneComponent* Root;

	/** Vertical hinge axis at the door edge (rotation Z swings the panel). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lazaret|Door")
	USceneComponent* DoorPivot;

private:
	float CurrentAngle = 0.f;
	float TargetAngle = 0.f;
};
