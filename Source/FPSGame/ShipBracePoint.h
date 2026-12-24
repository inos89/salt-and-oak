#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "ShipBracePoint.generated.h"

class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;

/**
 * Storm emergency brace (Salt & Oak finale):
 *  - BraceKind 0 "RiggingShroud": reef the main sail, tension the jury shroud with wet rope,
 *    lock the iron staple on the broken mast bandage (3 holds).
 *  - BraceKind 1 "LazaretBulkhead": shore the lazaret partition with an oak beam and wedge
 *    its post (2 holds). Keeps Henrik's wound closed through the storm exit.
 */
UCLASS()
class FPSGAME_API AShipBracePoint : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AShipBracePoint();

	// IInteractable
	virtual FText GetInteractionPrompt() const override;
	virtual float GetInteractionDuration() const override;
	virtual void OnInteractionCompleted(AActor* Interactor) override;

	/** 0 = rigging shroud, 1 = lazaret bulkhead. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Brace")
	int32 BraceKind = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Brace")
	int32 CompletedSteps = 0;

	UFUNCTION(BlueprintPure, Category = "Brace")
	int32 GetRequiredSteps() const { return BraceKind == 0 ? 3 : 2; }

	UFUNCTION(BlueprintPure, Category = "Brace")
	bool IsComplete() const { return CompletedSteps >= GetRequiredSteps(); }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Brace")
	UMaterialInterface* WoodMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Brace")
	UMaterialInterface* RopeMaterial;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Brace")
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Brace")
	UStaticMeshComponent* StepMeshA;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Brace")
	UStaticMeshComponent* StepMeshB;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Brace")
	UStaticMeshComponent* StepMeshC;

private:
	void RefreshStepVisuals();
};
