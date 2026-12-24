#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShipDeckModule.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;
class USceneComponent;

/**
 * Prototype deck module (20x12 m): textured deck floor + edge beams.
 * Floor top surface is at actor origin Z=0, so modules tile by placing origins at deck height.
 * Materials are assigned from the editor script (M_DeckPlanksGemini / MI_Ship_*).
 */
UCLASS()
class FPSGAME_API AShipDeckModule : public AActor
{
	GENERATED_BODY()

public:
	AShipDeckModule();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Deck")
	UMaterialInterface* DeckMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Deck")
	UMaterialInterface* BeamMaterial;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Deck")
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Deck")
	UStaticMeshComponent* DeckFloor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Deck")
	TArray<UStaticMeshComponent*> BeamMeshes;
};
