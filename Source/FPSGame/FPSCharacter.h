#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "FPSCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class AFPSWeapon;
class UInteractionComponent;
class UCharacterStateComponent;
class ASwimZone;
class AShipRoot;
class UKitchenPrepComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHealthChanged, float, NewHealth);

/** First-person player: camera at head height, sprint/jump, owns a weapon actor. */
UCLASS()
class FPSGAME_API AFPSCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AFPSCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void Jump() override;
	virtual void StopJumping() override;

	UFUNCTION(BlueprintPure, Category = "FPS|Health")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "FPS|Health")
	float GetMaxHealth() const { return MaxHealth; }

	AFPSWeapon* GetWeapon() const { return Weapon; }

	UInteractionComponent* GetInteractionComponent() const { return InteractionComponent; }

	UCharacterStateComponent* GetSurvivalState() const { return SurvivalState; }

	UKitchenPrepComponent* GetKitchenPrep() const { return KitchenPrep; }

	/** Galley prep input: hold off-hand brace, and cut stroke (LMB / knife swing). */
	UFUNCTION(BlueprintCallable, Category = "FPS|Galley")
	void StartBracePrep();

	UFUNCTION(BlueprintCallable, Category = "FPS|Galley")
	void StopBracePrep();

	UFUNCTION(BlueprintCallable, Category = "FPS|Galley")
	void TriggerCutStroke();

	/** Water / swimming state (Salt & Oak): wading is not simulated, entering a water column starts swimming. */
	UFUNCTION(BlueprintPure, Category = "FPS|Water")
	bool IsInWater() const { return bInWater; }

	UFUNCTION(BlueprintPure, Category = "FPS|Water")
	bool IsSwimmingNow() const;

	UFUNCTION(BlueprintPure, Category = "FPS|Water")
	bool IsHeadUnderwater() const { return bHeadUnderwater; }

	/** 0..1 how much of the capsule is below the surface. */
	UFUNCTION(BlueprintPure, Category = "FPS|Water")
	float GetWaterImmersion() const { return WaterImmersion; }

	/** Breath left (0..100); drains while the head is under the surface, refills above water. */
	UFUNCTION(BlueprintPure, Category = "FPS|Water")
	float GetAir() const { return Air; }

	/** Developer console helper: jumps above the nearest water zone to test swimming ("SwimTest"). */
	UFUNCTION(Exec)
	void SwimTest();

	/** Developer console helper: runs 3 galley prep scenarios (calm / storm no brace / storm braced). */
	UFUNCTION(Exec)
	void TestKitchenPrep();

	UPROPERTY(BlueprintAssignable, Category = "FPS|Health")
	FOnHealthChanged OnHealthChanged;

	/** Set from a Blueprint subclass (Enhanced Input assets) or leave null -> legacy DefaultInput.ini bindings are used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Input")
	UInputMappingContext* DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Input")
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Input")
	UInputAction* LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Input")
	UInputAction* JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Input")
	UInputAction* FireAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Input")
	UInputAction* SprintAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Input")
	UInputAction* ReloadAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Input")
	UInputAction* InteractAction;

	/** Optional Enhanced Input action for the off-hand brace during galley prep (legacy "Brace" / RMB is the fallback). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Input")
	UInputAction* BraceAction;

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void MoveLegacyForward(float Value);
	void MoveLegacyRight(float Value);
	void LookLegacyYaw(float Value);
	void LookLegacyPitch(float Value);
	void StartFireLegacy();
	void StopFireLegacy();
	void SetSprinting(bool bEnabled);
	void TryReload();
	void OnFireStarted(const FInputActionValue& Value);
	void OnFireCompleted(const FInputActionValue& Value);
	void OnSprintStarted(const FInputActionValue& Value);
	void OnSprintCompleted(const FInputActionValue& Value);
	void OnSprintPressedLegacy();
	void OnSprintReleasedLegacy();
	void OnInteractStarted(const FInputActionValue& Value);
	void OnInteractCompleted(const FInputActionValue& Value);
	void OnInteractPressedLegacy();
	void OnInteractReleasedLegacy();
	void OnBraceStarted(const FInputActionValue& Value);
	void OnBraceCompleted(const FInputActionValue& Value);
	void OnBracePressedLegacy();
	void OnBraceReleasedLegacy();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Camera")
	UCameraComponent* CameraComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Interaction")
	UInteractionComponent* InteractionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Survival")
	UCharacterStateComponent* SurvivalState;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Galley")
	TObjectPtr<UKitchenPrepComponent> KitchenPrep;

	/** Cut work added by one LMB/knife stroke. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Galley", meta = (ClampMin = "0.01"))
	float CutStrokeImpulse = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Combat")
	TSubclassOf<AFPSWeapon> WeaponClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Health", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Movement")
	float WalkSpeed = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Movement")
	float SprintSpeed = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Movement")
	float SwimSpeed = 300.f;

	/** Float line: how deep the capsule centre sits below the surface when afloat (fraction of half height). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water|Physics", meta = (ClampMin = "0.1", ClampMax = "1.2"))
	float FloatHeightFactor = 0.55f;

	/** Buoyancy spring stiffness (1/s^2) and damping (1/s): how fast the swimmer settles on the water surface. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water|Physics", meta = (ClampMin = "0.1"))
	float BuoyancyStiffness = 9.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water|Physics", meta = (ClampMin = "0.0"))
	float BuoyancyDamping = 4.2f;

	/** Limit of the spring acceleration and of vertical swim speed (cm/s^2, cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water|Physics", meta = (ClampMin = "10.0"))
	float MaxBuoyancyAccel = 1600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water|Physics", meta = (ClampMin = "10.0"))
	float MaxFloatVerticalSpeed = 420.f;

	/** How strongly the tilted wave surface pushes a floating swimmer down the wave face (cm/s^2 per unit slope). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water|Physics", meta = (ClampMin = "0.0"))
	float WaveDriftAccel = 16000.f;

	/** How fast a floating swimmer is carried by the water velocity (wave orbital motion / current), 1/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water|Physics", meta = (ClampMin = "0.0"))
	float CurrentCoupling = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water", meta = (ClampMin = "1.0"))
	float MaxAir = 100.f;

	/** Breath drain per second while the head is under the surface. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water")
	float AirDrainRate = 9.f;

	/** Breath refill per second above the surface. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water")
	float AirRefillRate = 28.f;

	/** Damage per drowning tick once the breath is gone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water")
	float DrownDamage = 8.f;

private:
	void UpdateWaterState(float DeltaSeconds);
	void UpdateAutoSwimTest(float DeltaSeconds);
	ASwimZone* FindWaterZoneAt(const FVector& Location) const;

	UPROPERTY()
	AFPSWeapon* Weapon = nullptr;

	UPROPERTY()
	TArray<TObjectPtr<ASwimZone>> WaterZones;

	UPROPERTY()
	TObjectPtr<ASwimZone> ActiveWaterZone = nullptr;

	UPROPERTY()
	TObjectPtr<AShipRoot> CachedShipRoot = nullptr;

	/** Seconds between AShipRoot lookups while the cache is empty. */
	float ShipSearchCooldown = 0.f;

	float WaterDebugTimer = 0.f;
	int32 WaterVolumeRestores = 0;
	bool bDivingNow = false;

	float Health = 100.f;
	bool bWantsToFire = false;
	bool bIsSprinting = false;

	// Water / swimming
	float Air = 100.f;
	float WaterImmersion = 0.f;
	float DrownTick = 0.f;
	bool bInWater = false;
	bool bHeadUnderwater = false;
	bool bSwimUpHeld = false;
	// Latest water sample under the swimmer (from the Water plugin body)
	FVector WaterSurfaceNormal = FVector::UpVector;
	FVector WaterSurfaceVelocity = FVector::ZeroVector;
	float WaterDepthAtPawn = 0.f;
	bool bWaterSampleValid = false;

	// Optional automated swim test (-SwimTest or "fps.AutoSwimTest 1"): drop into open water
	// 2 s after BeginPlay and log a summary after 15 s.
	bool bAutoSwimTest = false;
	bool bAutoSwimTestDropped = false;
	bool bAutoSwimTestSummaryLogged = false;
	float AutoSwimTestTimer = 2.f;
	float AutoSwimTestElapsed = 0.f;
	float AutoSwimTestSummaryTimer = 0.f;
	int32 AutoSwimTestWaterFrames = 0;
	int32 AutoSwimTestSwimmingFrames = 0;
	float AutoSwimTestMinRelZ = FLT_MAX;
	float AutoSwimTestMaxRelZ = -FLT_MAX;
	float AutoSwimTestMinImmersion = 1.f;
	float AutoSwimTestMaxImmersion = 0.f;
};
