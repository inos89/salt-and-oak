#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShipRoot.generated.h"

class UGalleonMotionComponent;
class USceneComponent;

/**
 * Ship platform root: every galleon mesh is attached to this actor, and the embedded
 * UGalleonMotionComponent pitches / rolls / heaves the whole ship as one body.
 *
 * Ship length runs along UE +X (stern -X, bow +X) after the Blender -> UE conversion, so:
 *   heel roll (port/starboard) = rotation around X (FRotator::Roll),
 *   bow/stern pitch            = rotation around Y (FRotator::Pitch),
 *   heave                      = world Z translation.
 *
 * The properties below stay the single tuning surface for the level: StormDirector writes
 * StormIntensity (0 calm .. 1 storm peak) and the root forwards it to the motion component.
 */
UCLASS()
class FPSGAME_API AShipRoot : public AActor
{
	GENERATED_BODY()

public:
	AShipRoot();

	virtual void Tick(float DeltaSeconds) override;

	/** 0 = calm, 1 = storm peak (StormDirector / HoldFloodSystem drive this). 0.45 = nominal weather. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Motion")
	float StormIntensity = 0.45f;

	/** Max bow/stern pitch amplitude, degrees (at nominal StormIntensity 0.45). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Motion")
	float PitchAmplitudeDeg = 3.2f;

	/** Max heel roll amplitude, degrees (at nominal StormIntensity 0.45). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Motion")
	float RollAmplitudeDeg = 6.5f;

	/** Max vertical heave amplitude, cm (at nominal StormIntensity 0.45). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Motion")
	float HeaveAmplitudeCm = 45.f;

	UPROPERTY(BlueprintReadOnly, Category = "Ship|Motion")
	float CurrentPitchDeg = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Ship|Motion")
	float CurrentRollDeg = 0.f;

	/** Heel angle magnitude (side-to-side) for flood/stability hooks. */
	UFUNCTION(BlueprintPure, Category = "Ship|Motion")
	float GetHeelDeg() const;

	/** Motion component (tilt, angular velocity, deck slide acceleration for mini-games). */
	UFUNCTION(BlueprintPure, Category = "Ship|Motion")
	UGalleonMotionComponent* GetGalleonMotion() const { return Motion; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Motion")
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Motion")
	UGalleonMotionComponent* Motion;
};
