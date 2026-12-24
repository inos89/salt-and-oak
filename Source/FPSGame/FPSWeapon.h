#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FPSWeapon.generated.h"

class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;
class UCameraComponent;

/** Hitscan rifle placeholder: cube receiver + cylinder barrel until a real mesh is imported. */
UCLASS()
class FPSGAME_API AFPSWeapon : public AActor
{
	GENERATED_BODY()

public:
	AFPSWeapon();

	/** Owner pawn/camera are set by AFPSCharacter right after spawning. */
	void SetOwnerPawn(APawn* InPawn, UCameraComponent* InCamera);

	UFUNCTION(BlueprintCallable, Category = "FPS|Weapon")
	void Fire();

	UFUNCTION(BlueprintCallable, Category = "FPS|Weapon")
	void Reload();

	UFUNCTION(BlueprintPure, Category = "FPS|Weapon")
	bool IsReloading() const { return bIsReloading; }

	UFUNCTION(BlueprintPure, Category = "FPS|Weapon")
	int32 GetAmmoInMagazine() const { return AmmoInMagazine; }

	UFUNCTION(BlueprintPure, Category = "FPS|Weapon")
	int32 GetReserveAmmo() const { return ReserveAmmo; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Weapon")
	int32 MagazineSize = 30;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Weapon")
	float Damage = 34.f;

	/** Shots per minute. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Weapon")
	float FireRateRPM = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Weapon")
	float Range = 10000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Weapon")
	float ReloadTimeSeconds = 1.2f;

protected:
	virtual void BeginPlay() override;

private:
	void FinishReload();
	void HideMuzzleFlash();

	UPROPERTY(VisibleAnywhere)
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* ReceiverMesh;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* BarrelMesh;

	UPROPERTY(VisibleAnywhere)
	UPointLightComponent* MuzzleFlashLight;

	UPROPERTY()
	APawn* OwnerPawn = nullptr;

	UPROPERTY()
	UCameraComponent* OwnerCamera = nullptr;

	int32 AmmoInMagazine = 30;
	int32 ReserveAmmo = 120;
	bool bIsReloading = false;
	float LastFireTime = -100.f;

	FTimerHandle ReloadTimerHandle;
	FTimerHandle MuzzleTimerHandle;
};
