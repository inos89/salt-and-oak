#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "SurvivalStations.generated.h"

class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;

/** Water barrel station: drink to restore Hydration (diegetic, no HUD numbers). */
UCLASS()
class FPSGAME_API AWaterBarrel : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AWaterBarrel();

	// IInteractable
	virtual FText GetInteractionPrompt() const override { return FText::FromString(TEXT("Напиться из бочки")); }
	virtual float GetInteractionDuration() const override { return 0.6f; }
	virtual void OnInteractionCompleted(AActor* Interactor) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Barrel")
	UMaterialInterface* WoodMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Barrel")
	UMaterialInterface* WaterMaterial;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Survival|Barrel")
	USceneComponent* Root;
};

/** Bedroll station: hold to sleep (restores Energy/Warmth, costs time/water/food). */
UCLASS()
class FPSGAME_API ABedRoll : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	ABedRoll();

	// IInteractable
	virtual FText GetInteractionPrompt() const override { return FText::FromString(TEXT("Лечь и поспать")); }
	virtual float GetInteractionDuration() const override { return HoldSeconds; }
	virtual void OnInteractionCompleted(AActor* Interactor) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Bed")
	UMaterialInterface* ClothMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Bed")
	float HoldSeconds = 2.f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Survival|Bed")
	USceneComponent* Root;
};
