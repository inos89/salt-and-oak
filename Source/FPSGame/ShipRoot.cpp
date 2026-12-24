#include "ShipRoot.h"
#include "GalleonMotionComponent.h"
#include "Components/SceneComponent.h"

namespace
{
	// StormIntensity value that corresponds to the motion component's nominal SeaRoughness (1x).
	constexpr float NominalStormIntensity = 0.45f;
}

AShipRoot::AShipRoot()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Motion = CreateDefaultSubobject<UGalleonMotionComponent>(TEXT("GalleonMotion"));
	Motion->SeaRoughness = 0.35f;
}

void AShipRoot::BeginPlay()
{
	Super::BeginPlay();

	if (Motion)
	{
		Motion->MaxRollDegrees = RollAmplitudeDeg;
		Motion->MaxPitchDegrees = PitchAmplitudeDeg;
		Motion->MaxHeaveCm = HeaveAmplitudeCm;
		Motion->RoughnessScale = FMath::Clamp(StormIntensity / NominalStormIntensity, 0.0f, 3.0f);
	}
}

void AShipRoot::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!Motion)
	{
		return;
	}

	// Keep the level's single tuning surface in sync with the component. A one-frame delay
	// between StormDirector writing StormIntensity and the component using it is invisible.
	Motion->MaxRollDegrees = RollAmplitudeDeg;
	Motion->MaxPitchDegrees = PitchAmplitudeDeg;
	Motion->MaxHeaveCm = HeaveAmplitudeCm;
	Motion->RoughnessScale = FMath::Clamp(StormIntensity / NominalStormIntensity, 0.0f, 3.0f);

	CurrentRollDeg = Motion->GetHeelDeg();
	CurrentPitchDeg = Motion->GetPitchDeg();
}

float AShipRoot::GetHeelDeg() const
{
	return Motion ? Motion->GetHeelDeg() : 0.f;
}
