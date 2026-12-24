#include "GalleonMotionComponent.h"
#include "GameFramework/Actor.h"

UGalleonMotionComponent::UGalleonMotionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Move the ship BEFORE physics and CharacterMovement so riders see the fresh base this frame.
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UGalleonMotionComponent::BeginPlay()
{
	Super::BeginPlay();

	if (AActor* Owner = GetOwner())
	{
		InitialLocation = Owner->GetActorLocation();
		InitialRotation = Owner->GetActorRotation();
		PreviousRotation = InitialRotation;
		CurrentShipRotation = InitialRotation;
		bInitialized = true;
	}
}

void UGalleonMotionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* Owner = GetOwner();
	if (!Owner || DeltaTime <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	if (!bInitialized)
	{
		// Component added at runtime after BeginPlay: capture the rest pose on the first tick.
		InitialLocation = Owner->GetActorLocation();
		InitialRotation = Owner->GetActorRotation();
		PreviousRotation = InitialRotation;
		bInitialized = true;
	}

	// Clamp long hitches so the ship never teleports between two frames.
	const float Dt = FMath::Clamp(DeltaTime, 0.0f, 0.05f);
	RunningTime += Dt;

	const float Roughness = FMath::Clamp(SeaRoughness * RoughnessScale, 0.0f, 3.0f);

	// Sum of two asynchronous harmonics: main swell + secondary wave.
	// Heel period ~7-9 s, pitch period ~5-6 s; heave follows the slow swell.
	const float RollWave = FMath::Sin(RunningTime * 0.85f) * 0.75f + FMath::Sin(RunningTime * 1.43f + 1.1f) * 0.25f;
	const float PitchWave = FMath::Sin(RunningTime * 1.15f + 0.5f) * 0.70f + FMath::Cos(RunningTime * 1.90f) * 0.30f;
	const float HeaveWave = FMath::Sin(RunningTime * 1.05f + 0.3f);

	const float TargetRoll = RollWave * MaxRollDegrees * Roughness;   // heel (around X)
	const float TargetPitch = PitchWave * MaxPitchDegrees * Roughness; // bow/stern (around Y)
	const float TargetHeave = HeaveWave * MaxHeaveCm * Roughness;

	CurrentShipRotation = InitialRotation + FRotator(TargetPitch, 0.0f, TargetRoll);
	const FVector TargetLocation = InitialLocation + FVector(0.0f, 0.0f, TargetHeave);

	// Sweep = false for the hull itself; TG_PrePhysics makes CharacterMovement treat the moving,
	// rotating owner as a base platform and carry the player with it.
	Owner->SetActorLocationAndRotation(TargetLocation, CurrentShipRotation, false, nullptr, ETeleportType::None);

	const FRotator DeltaRot = (CurrentShipRotation - PreviousRotation).GetNormalized();
	CurrentAngularVelocity = FVector(DeltaRot.Roll, DeltaRot.Pitch, DeltaRot.Yaw) / Dt;
	PreviousRotation = CurrentShipRotation;
}

float UGalleonMotionComponent::GetHeelDeg() const
{
	return bInitialized ? FMath::Abs(FRotator::NormalizeAxis(CurrentShipRotation.Roll - InitialRotation.Roll)) : 0.0f;
}

float UGalleonMotionComponent::GetPitchDeg() const
{
	return bInitialized ? FMath::Abs(FRotator::NormalizeAxis(CurrentShipRotation.Pitch - InitialRotation.Pitch)) : 0.0f;
}

FVector UGalleonMotionComponent::GetDeckSlideAcceleration() const
{
	// Project gravity onto the tilted deck plane: keep only the component tangent to the deck.
	if (const AActor* Owner = GetOwner())
	{
		const FVector Gravity(0.0f, 0.0f, -980.0f);
		const FVector DeckUp = Owner->GetActorUpVector();
		return Gravity - FVector::DotProduct(Gravity, DeckUp) * DeckUp;
	}
	return FVector::ZeroVector;
}
