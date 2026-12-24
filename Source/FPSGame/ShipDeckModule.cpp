#include "ShipDeckModule.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AShipDeckModule::AShipDeckModule()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	DeckFloor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DeckFloor"));
	DeckFloor->SetupAttachment(Root);
	DeckFloor->SetRelativeLocation(FVector(0.f, 0.f, -10.f));
	DeckFloor->SetRelativeScale3D(FVector(20.f, 12.f, 0.2f));
	if (CubeMesh.Succeeded())
	{
		DeckFloor->SetStaticMesh(CubeMesh.Object);
	}

	// Edge beams under the deck rim (visible from below/side in the test scene).
	const FVector BeamOffsets[] = {
		FVector(0.f, -590.f, -35.f),
		FVector(0.f, 590.f, -35.f),
		FVector(-990.f, 0.f, -35.f),
		FVector(990.f, 0.f, -35.f)
	};
	const FVector BeamScales[] = {
		FVector(20.f, 0.2f, 0.5f),
		FVector(20.f, 0.2f, 0.5f),
		FVector(0.2f, 12.f, 0.5f),
		FVector(0.2f, 12.f, 0.5f)
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(BeamOffsets); ++i)
	{
		UStaticMeshComponent* Beam = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("EdgeBeam_%d"), i));
		Beam->SetupAttachment(Root);
		Beam->SetRelativeLocation(BeamOffsets[i]);
		Beam->SetRelativeScale3D(BeamScales[i]);
		if (CubeMesh.Succeeded())
		{
			Beam->SetStaticMesh(CubeMesh.Object);
		}
		BeamMeshes.Add(Beam);
	}
}

void AShipDeckModule::BeginPlay()
{
	Super::BeginPlay();

	if (DeckMaterial)
	{
		DeckFloor->SetMaterial(0, DeckMaterial);
	}
	if (BeamMaterial)
	{
		for (UStaticMeshComponent* Beam : BeamMeshes)
		{
			if (Beam)
			{
				Beam->SetMaterial(0, BeamMaterial);
			}
		}
	}
}
