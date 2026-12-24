#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "NavigatorHenrik.generated.h"

class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;

/**
 * Master Henrik van Dijk, wounded navigator in the lazaret (seated pose, primitives).
 * Treatment chain via IInteractable: inspect -> soak dressing -> disinfect with rum
 * -> clean bandage. Trust/Debt axes gate his dialogue lines and bearing hints.
 */
UCLASS()
class FPSGAME_API ANavigatorHenrik : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	ANavigatorHenrik();

	virtual void Tick(float DeltaSeconds) override;

	// IInteractable
	virtual FText GetInteractionPrompt() const override;
	virtual float GetInteractionDuration() const override;
	virtual void OnInteractionCompleted(AActor* Interactor) override;

	/** 0 = inspect, 1 = soaked, 2 = disinfected, 3 = bandaged (then dialogue). */
	UPROPERTY(BlueprintReadOnly, Category = "Henrik")
	int32 TreatmentStage = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Henrik")
	float Trust = 30.f;

	UPROPERTY(BlueprintReadOnly, Category = "Henrik")
	float Debt = 0.f;

	/** 0 Closed-off, 1 Alliance, 2 Rupture (derived from Trust). */
	UPROPERTY(BlueprintReadOnly, Category = "Henrik")
	int32 State = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Henrik")
	float Fever = 80.f;

	/** Storm exit event: the lazaret brace gives way and the old wound opens again. */
	UFUNCTION(BlueprintCallable, Category = "Henrik")
	void ApplyStormSetback();

	UFUNCTION(BlueprintPure, Category = "Henrik")
	bool HasStormSetback() const { return bStormSetback; }

	/** True after the storm reopened the wound (fever lingers, ending A/B flags it). */
	UPROPERTY(BlueprintReadOnly, Category = "Henrik")
	bool bStormSetback = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Henrik|Materials")
	UMaterialInterface* SkinMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Henrik|Materials")
	UMaterialInterface* CoatMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Henrik|Materials")
	UMaterialInterface* BandageCleanMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Henrik|Materials")
	UMaterialInterface* BandageWetMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Henrik|Materials")
	UMaterialInterface* IronMaterial;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Henrik")
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Henrik")
	UStaticMeshComponent* BandageMesh;

private:
	void RefreshState();
	FText GetDialogueLine() const;

	bool bTreated = false;
};
