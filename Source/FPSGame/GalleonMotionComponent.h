#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GalleonMotionComponent.generated.h"

/**
 * Procedural sea-keeping for a ship platform ("Salt & Oak" Step 1).
 *
 * Put this component on the root actor of a ship (AShipRoot in C++ / BP_Galleon in Blueprints).
 * It synthesises a two-harmonic swell (main swell + secondary wave) and moves the owner as one
 * rigid body: heave along world Z, heel (side-to-side roll around the ship's long X axis) and
 * pitch (bow/stern around the transverse Y axis).
 *
 * The component ticks in TG_PrePhysics so CharacterMovementComponent sees the updated deck as a
 * moving base in the same frame (no "camera jerk" on turns). The current tilt is exposed both as
 * rotation and as a deck tangent acceleration so mini-games (knife / potato sliding on a galley
 * board) can reuse the same wave phasing.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class FPSGAME_API UGalleonMotionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGalleonMotionComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Sea state: 0.1 calm, 0.35 gentle swell, 1.0 fresh breeze, 2.5 storm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sea State")
	float SeaRoughness = 0.35f;

	/** Extra multiplier on SeaRoughness (AShipRoot drives it from StormDirector's StormIntensity). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sea State")
	float RoughnessScale = 1.0f;

	/** Max heel roll (port/starboard, rotation around the ship's long X axis), degrees at roughness 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Galleon Motion")
	float MaxRollDegrees = 6.5f;

	/** Max pitch (bow up/down, rotation around the transverse Y axis), degrees at roughness 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Galleon Motion")
	float MaxPitchDegrees = 3.2f;

	/** Max vertical heave, cm at roughness 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Galleon Motion")
	float MaxHeaveCm = 45.0f;

	/** World-space rotation applied to the owner this tick (initial rotation + heave/pitch/roll). */
	UPROPERTY(BlueprintReadOnly, Category = "Galleon Motion")
	FRotator CurrentShipRotation;

	/** Current angular velocity in deg/s: X = roll rate, Y = pitch rate, Z = yaw rate. */
	UPROPERTY(BlueprintReadOnly, Category = "Galleon Motion")
	FVector CurrentAngularVelocity;

	/** Current heel (side-to-side) angle magnitude in degrees. */
	UFUNCTION(BlueprintPure, Category = "Galleon Motion")
	float GetHeelDeg() const;

	/** Current pitch (bow up/down) angle in degrees. */
	UFUNCTION(BlueprintPure, Category = "Galleon Motion")
	float GetPitchDeg() const;

	/** Effective roughness actually applied = SeaRoughness * RoughnessScale. */
	UFUNCTION(BlueprintPure, Category = "Galleon Motion")
	float GetEffectiveRoughness() const { return SeaRoughness * RoughnessScale; }

	/**
	 * World-space tangential acceleration on the tilted deck: gravity projected onto the deck plane.
	 * This is what makes a knife or a potato slide across the galley board when the ship heels.
	 */
	UFUNCTION(BlueprintPure, Category = "Galleon Motion")
	FVector GetDeckSlideAcceleration() const;

private:
	FVector InitialLocation = FVector::ZeroVector;
	FRotator InitialRotation = FRotator::ZeroRotator;
	FRotator PreviousRotation = FRotator::ZeroRotator;
	float RunningTime = 0.0f;
	bool bInitialized = false;
};
