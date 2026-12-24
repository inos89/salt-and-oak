#include "SurvivalStations.h"
#include "CharacterStateComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "FPSGame.h"
#include "UObject/ConstructorHelpers.h"

// ---------------- Water barrel ----------------

AWaterBarrel::AWaterBarrel()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	UStaticMeshComponent* Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BarrelBody"));
	Body->SetupAttachment(Root);
	Body->SetRelativeLocation(FVector(0.f, 0.f, 46.f));
	Body->SetRelativeScale3D(FVector(0.68f, 0.68f, 0.92f));
	if (CylinderMesh.Succeeded())
	{
		Body->SetStaticMesh(CylinderMesh.Object);
	}

	for (int32 i = 0; i < 2; ++i)
	{
		UStaticMeshComponent* Band = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("BarrelBand_%d"), i));
		Band->SetupAttachment(Root);
		Band->SetRelativeLocation(FVector(0.f, 0.f, i == 0 ? 22.f : 72.f));
		// No torus in /Engine/BasicShapes: iron hoops are thin cylinder rings around the staves.
		Band->SetRelativeScale3D(FVector(0.72f, 0.72f, 0.07f));
		if (CylinderMesh.Succeeded())
		{
			Band->SetStaticMesh(CylinderMesh.Object);
		}
	}

	UStaticMeshComponent* Top = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BarrelWaterTop"));
	Top->SetupAttachment(Root);
	Top->SetRelativeLocation(FVector(0.f, 0.f, 90.f));
	Top->SetRelativeScale3D(FVector(0.6f, 0.6f, 0.06f));
	Top->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylinderMesh.Succeeded())
	{
		Top->SetStaticMesh(CylinderMesh.Object);
	}

	// Ladle hanging on the side
	UStaticMeshComponent* Ladle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ladle"));
	Ladle->SetupAttachment(Root);
	Ladle->SetRelativeLocation(FVector(38.f, 0.f, 62.f));
	Ladle->SetRelativeScale3D(FVector(0.14f, 0.14f, 0.5f));
	Ladle->SetRelativeRotation(FRotator(0.f, 0.f, 24.f));
	if (CubeMesh.Succeeded())
	{
		Ladle->SetStaticMesh(CubeMesh.Object);
	}
}

void AWaterBarrel::BeginPlay()
{
	Super::BeginPlay();

	for (UActorComponent* Comp : GetComponents())
	{
		if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Comp))
		{
			if (Mesh->GetName().Contains(TEXT("WaterTop")))
			{
				if (WaterMaterial)
				{
					Mesh->SetMaterial(0, WaterMaterial);
				}
			}
			else if (WoodMaterial)
			{
				Mesh->SetMaterial(0, WoodMaterial);
			}
		}
	}
}

void AWaterBarrel::OnInteractionCompleted(AActor* Interactor)
{
	if (UCharacterStateComponent* State = Interactor ? Interactor->FindComponentByClass<UCharacterStateComponent>() : nullptr)
	{
		State->DrinkWater();
	}
	else
	{
		UE_LOG(LogFPSGame, Warning, TEXT("WaterBarrel: no CharacterStateComponent on interactor"));
	}
}

// ---------------- Bedroll ----------------

ABedRoll::ABedRoll()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	UStaticMeshComponent* Mat = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BedrollMat"));
	Mat->SetupAttachment(Root);
	Mat->SetRelativeLocation(FVector(0.f, 0.f, 12.f));
	Mat->SetRelativeScale3D(FVector(1.9f, 0.8f, 0.16f));
	if (CubeMesh.Succeeded())
	{
		Mat->SetStaticMesh(CubeMesh.Object);
	}

	UStaticMeshComponent* Pillow = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BedrollPillow"));
	Pillow->SetupAttachment(Root);
	Pillow->SetRelativeLocation(FVector(-72.f, 0.f, 22.f));
	Pillow->SetRelativeScale3D(FVector(0.4f, 0.55f, 0.18f));
	if (CubeMesh.Succeeded())
	{
		Pillow->SetStaticMesh(CubeMesh.Object);
	}

	// Rolled end (the roll itself)
	UStaticMeshComponent* Roll = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BedrollRoll"));
	Roll->SetupAttachment(Root);
	Roll->SetRelativeLocation(FVector(88.f, 0.f, 20.f));
	Roll->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	Roll->SetRelativeScale3D(FVector(0.34f, 0.34f, 0.8f));
	if (CylinderMesh.Succeeded())
	{
		Roll->SetStaticMesh(CylinderMesh.Object);
	}
}

void ABedRoll::BeginPlay()
{
	Super::BeginPlay();

	if (ClothMaterial)
	{
		for (UActorComponent* Comp : GetComponents())
		{
			if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Comp))
			{
				Mesh->SetMaterial(0, ClothMaterial);
			}
		}
	}
}

void ABedRoll::OnInteractionCompleted(AActor* Interactor)
{
	if (UCharacterStateComponent* State = Interactor ? Interactor->FindComponentByClass<UCharacterStateComponent>() : nullptr)
	{
		State->SleepRestore();
	}
	else
	{
		UE_LOG(LogFPSGame, Warning, TEXT("BedRoll: no CharacterStateComponent on interactor"));
	}
}
