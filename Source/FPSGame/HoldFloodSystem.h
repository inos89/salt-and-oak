#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HoldFloodSystem.generated.h"

class ABreachRepairPoint;
class AShipRoot;
class UMaterialInterface;
class UStaticMeshComponent;
class USceneComponent;

/**
 * Hold flooding prototype (Salt & Oak vertical slice):
 * V_water starts at 450/1000, leaks add inflow, hand pump strokes drain it.
 * Demo time compression: TimeScale multiplies water dynamics (1 real sec = TimeScale game sec).
 * At 750+ the ship loses stability (overflow), at 1000 it founders (log only in prototype).
 */
UCLASS()
class FPSGAME_API AHoldFloodSystem : public AActor
{
	GENERATED_BODY()

public:
	AHoldFloodSystem();

	virtual void Tick(float DeltaSeconds) override;

	void RegisterBreach(ABreachRepairPoint* Breach);
	void PumpStroke(float Units);

	UPROPERTY(BlueprintReadOnly, Category = "Flood")
	float WaterVolume = 450.f;

	UPROPERTY(BlueprintReadOnly, Category = "Flood")
	float InflowPerMinute = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood")
	float Capacity = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood")
	float OverflowThreshold = 750.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood", meta = (ClampMin = "1.0"))
	float TimeScale = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood")
	UMaterialInterface* WaterMaterial;

	/** 0 calm .. 1 storm peak: wave inflow bonus + patch-tear rolls; mirrored onto ShipRoot motion. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood|Storm", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StormIntensity = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flood|Storm")
	AShipRoot* ShipRootRef;

	UFUNCTION(BlueprintPure, Category = "Flood")
	bool IsOverflowing() const { return WaterVolume >= OverflowThreshold; }

	/** Breaches that still leak (repair stage below sealed). Used by the storm ending. */
	UFUNCTION(BlueprintPure, Category = "Flood")
	int32 CountUnsealedBreaches() const;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flood")
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flood")
	UStaticMeshComponent* WaterPlane;

private:
	UPROPERTY()
	TArray<ABreachRepairPoint*> Breaches;

	bool bWasOverflowing = false;
	bool bWasCritical = false;
	float StormCheckTimer = 0.f;
};
