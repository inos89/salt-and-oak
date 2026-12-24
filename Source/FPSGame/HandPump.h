#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "HandPump.generated.h"

class AHoldFloodSystem;
class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;

/**
 * Hand pump: each completed hold cycle is one stroke draining the flood system.
 * Stroke amount matches the balance rate (40 units/min at demo timescale).
 */
UCLASS()
class FPSGAME_API AHandPump : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AHandPump();

	virtual void Tick(float DeltaSeconds) override;

	// IInteractable
	virtual FText GetInteractionPrompt() const override { return FText::FromString(TEXT("Качать помпу")); }
	virtual float GetInteractionDuration() const override { return StrokeSeconds; }
	virtual void OnInteractionCompleted(AActor* Interactor) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood|Pump")
	AHoldFloodSystem* FloodSystem;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood|Pump")
	UMaterialInterface* WoodMaterial;

	/** Game-seconds per pump stroke cycle (hold duration). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood|Pump")
	float StrokeSeconds = 0.8f;

	/** Pump capacity in volume units per game-minute (balance: 40). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood|Pump")
	float PumpRatePerMinute = 40.f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flood|Pump")
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flood|Pump")
	USceneComponent* LeverPivot;

private:
	float LeverPhase = -1.f; // <0 idle, 0..PI animating a stroke
};
