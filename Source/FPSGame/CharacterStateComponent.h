#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CharacterStateComponent.generated.h"

class UCameraComponent;

/**
 * Thomas survival state (Salt & Oak): diegetic, no HUD numbers.
 * Hydration / Satiety / Energy / Warmth 0..100 drain over time; low values
 * desaturate the frame, deepen vignette, tremble the hands (interaction skill
 * penalty) and shake the camera. Restored by water barrel / bedroll stations.
 */
UCLASS(ClassGroup = (Survival), meta = (BlueprintSpawnableComponent))
class FPSGAME_API UCharacterStateComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCharacterStateComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Survival")
	void DrinkWater();

	UFUNCTION(BlueprintCallable, Category = "Survival")
	void SleepRestore();

	UFUNCTION(BlueprintCallable, Category = "Survival")
	void EatRation();

	/** 0.55..1.0 multiplier for interaction speed when exhausted/cold/hungry. */
	UFUNCTION(BlueprintPure, Category = "Survival")
	float GetTremorFactor() const;

	UPROPERTY(BlueprintReadOnly, Category = "Survival")
	float Hydration = 85.f;

	UPROPERTY(BlueprintReadOnly, Category = "Survival")
	float Satiety = 80.f;

	UPROPERTY(BlueprintReadOnly, Category = "Survival")
	float Energy = 90.f;

	UPROPERTY(BlueprintReadOnly, Category = "Survival")
	float Warmth = 85.f;

	/** Demo drains per real second (visible in minutes, compressed vs full-day rates). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Rates")
	float HydrationDrainPerSec = 0.21f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Rates")
	float SatietyDrainPerSec = 0.11f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Rates")
	float EnergyDrainPerSec = 0.17f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Rates")
	float SprintExtraDrainPerSec = 0.4f;

private:
	void ApplyCameraEffects(float DeltaTime);

	UPROPERTY()
	UCameraComponent* CachedCamera = nullptr;

	bool bLoggedThirst = false;
	bool bLoggedHunger = false;
	bool bLoggedExhaustion = false;
};
