#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "BreachRepairPoint.generated.h"

class AHoldFloodSystem;
class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;

/**
 * One hull breach repair chain (Salt & Oak):
 * 0 open jet -> 1 wedged (drips) -> 2 trimmed -> 3 board nailed (nail defects by skill)
 * -> 4 oakumed -> 5 tarred hot (sealed). Leak rate scales per stage (see GetCurrentLeakRate).
 */
UCLASS()
class FPSGAME_API ABreachRepairPoint : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	ABreachRepairPoint();

	// IInteractable
	virtual FText GetInteractionPrompt() const override;
	virtual float GetInteractionDuration() const override;
	virtual void OnInteractionCompleted(AActor* Interactor) override;

	/** Current inflow contribution in units/minute for AHoldFloodSystem. */
	UFUNCTION(BlueprintPure, Category = "Flood|Breach")
	float GetCurrentLeakRate() const;

	/** Storm/event hook: regress the repair (e.g. patch torn off -> back to wedged). */
	UFUNCTION(BlueprintCallable, Category = "Flood|Breach")
	void ForceStage(int32 NewStage);

	/** Scripted storm anchor: starts hidden and unregistered, opens mid-storm via ActivateBreach(). */
	UFUNCTION(BlueprintCallable, Category = "Flood|Breach")
	void ActivateBreach();

	virtual bool CanInteract(AActor* Interactor) const override { return bActive && Interactor != nullptr; }

	/** True once the seam has opened (always true unless bStartsSealed). */
	UPROPERTY(BlueprintReadOnly, Category = "Flood|Breach")
	bool bActive = true;

	/** Set in the level so a scripted "old seam" breach opens when the storm hits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood|Breach")
	bool bStartsSealed = false;

	/** Oak patch (true) survives storms far better than pine (false). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood|Breach")
	bool bPatchOak = true;

	UPROPERTY(BlueprintReadOnly, Category = "Flood|Breach")
	int32 RepairStage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood|Breach")
	float LeakRateOpen = 25.f;

	/** Cold tar only seals partially (leak x0.6 instead of x0.05) until reheated. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood|Breach")
	bool bTarHot = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood|Breach")
	AHoldFloodSystem* FloodSystem;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood|Breach")
	UMaterialInterface* WoodMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood|Breach")
	UMaterialInterface* DamagedWoodMaterial;

	UPROPERTY(BlueprintReadOnly, Category = "Flood|Breach")
	int32 WastedNails = 0;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flood|Breach")
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flood|Breach")
	UStaticMeshComponent* WedgeMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flood|Breach")
	UStaticMeshComponent* BoardMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flood|Breach")
	UStaticMeshComponent* TarMesh;

private:
	void RefreshStageVisuals();
};
