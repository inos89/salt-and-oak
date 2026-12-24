#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "CannonActor.generated.h"

class UMaterialInterface;
class UPointLightComponent;
class USceneComponent;

/**
 * Interactive naval cannon (Salt & Oak): loading state machine
 * 0 sponge -> 1 powder charge -> 2 ram -> 3 ball -> 4 wad -> 5 vent prime
 * -> 6 aim wedge -> 7 FIRE with physical recoil limited by the breeching ropes.
 * Local axes: +Y muzzle forward, +X trunnion axis, +Z up.
 */
UCLASS()
class FPSGAME_API ACannonActor : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	ACannonActor();

	virtual void Tick(float DeltaSeconds) override;

	// IInteractable
	virtual FText GetInteractionPrompt() const override;
	virtual float GetInteractionDuration() const override;
	virtual void OnInteractionCompleted(AActor* Interactor) override;

	/** 0..6 loading stages, 7 = ready to fire. */
	UPROPERTY(BlueprintReadOnly, Category = "Cannon")
	int32 LoadStage = 0;

	/** Barrel elevation in degrees (around trunnion X axis), set by aiming wedge stage. */
	UPROPERTY(BlueprintReadOnly, Category = "Cannon")
	float AimElevationDeg = 2.f;

	/** Current recoil offset of the carriage (cm aft, negative Y), for animation/debug. */
	UPROPERTY(BlueprintReadOnly, Category = "Cannon")
	float RecoilOffsetCm = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cannon")
	UMaterialInterface* WoodMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cannon")
	UMaterialInterface* IronMaterial;

	/** Breeching rope max recoil travel in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cannon")
	float MaxRecoilCm = 160.f;

	/** Storm event: the stopper rope snaps and the carriage starts slamming into the bulkhead. */
	UFUNCTION(BlueprintCallable, Category = "Cannon")
	void BreakBrake();

	UFUNCTION(BlueprintPure, Category = "Cannon")
	bool IsBrakeFailed() const { return bBrakeFailed; }

	/** True while the carriage is unsecured; the next interaction wedges the carriage. */
	UPROPERTY(BlueprintReadOnly, Category = "Cannon")
	bool bBrakeFailed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cannon")
	float Damage = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cannon")
	float ShotRangeCm = 6000.f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon")
	USceneComponent* Root;

	/** Whole rolling carriage (cheeks, transoms, wheels): recoils along -Y. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon")
	USceneComponent* CarriageRoot;

	/** Barrel pivot at the trunnion axis: rotation X = elevation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon")
	USceneComponent* BarrelPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon")
	UPointLightComponent* MuzzleFlashLight;

private:
	void Fire(AActor* Interactor);
	void HideMuzzleFlash();

	float RecoilVelocityCmS = 0.f;
	float TimeSinceFire = 100.f;
	float BrakeSlapTimer = 0.f;
	FTimerHandle MuzzleTimerHandle;
};
