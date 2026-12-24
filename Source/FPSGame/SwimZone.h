#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SwimZone.generated.h"

class APhysicsVolume;
class USceneComponent;

/**
 * Swimming gameplay volume for the built-in Water plugin (Salt & Oak).
 *
 * The sea itself is rendered and simulated by the engine's Water plugin actors placed in the level:
 *   - AWaterZone (plugin)  - bounds of the water mesh / water info
 *   - AWaterBodyOcean      - the ocean surface (waves, material, underwater post process)
 * This actor only provides the gameplay water column for the player pawn:
 *   - surface height is queried from the linked water body (UWaterBodyComponent::GetWaterSurfaceInfoAtLocation),
 *   - inside HalfExtent (XY) and below the surface the pawn's capsule is pointed at this zone's
 *     water APhysicsVolume, so CharacterMovementComponent enters its native MOVE_Swimming mode.
 */
UCLASS()
class FPSGAME_API ASwimZone : public AActor
{
	GENERATED_BODY()

public:
	ASwimZone();

	/** Half size of the gameplay water area in cm (X/Y around the actor). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water")
	FVector2D HalfExtent = FVector2D(8000.f, 8000.f);

	/** Water column depth below the surface in cm (how far down the swimmer stays in water). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water")
	float Depth = 4000.f;

	/** Drag inside the water (CharacterMovement volume FluidFriction). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water")
	float FluidFriction = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water")
	float TerminalVelocity = 600.f;

	/** Water plugin water body actor (AWaterBodyOcean / Lake / Custom) whose surface this zone follows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water")
	TObjectPtr<AActor> WaterBodyActor = nullptr;

	UFUNCTION(BlueprintPure, Category = "Water")
	bool IsInsideXY(const FVector& WorldLocation) const;

	/** World-space water surface height at the given location (from the water body, with waves when available). */
	UFUNCTION(BlueprintPure, Category = "Water")
	float GetSurfaceZAt(const FVector& WorldLocation) const;

	/**
	 * Full water state at a location from the Water plugin body: surface height (swell included),
	 * surface normal (wave slope), water velocity (wave orbital motion / current) and water depth.
	 * Returns false when no water body is linked (outputs fall back to this zone's flat surface).
	 */
	bool GetWaterSampleAt(const FVector& WorldLocation, float& OutSurfaceZ, FVector& OutSurfaceNormal, FVector& OutSurfaceVelocity, float& OutWaterDepth) const;

	UFUNCTION(BlueprintPure, Category = "Water")
	float GetBaseSurfaceZ() const { return GetActorLocation().Z; }

	/** Water physics volume handed to the swimmer's capsule (created in BeginPlay). */
	UFUNCTION(BlueprintPure, Category = "Water")
	APhysicsVolume* GetWaterPhysicsVolume() const { return WaterVolume; }

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Water", meta = (AllowPrivateAccess = "true"))
	USceneComponent* Root;

	UPROPERTY(Transient)
	APhysicsVolume* WaterVolume = nullptr;
};
