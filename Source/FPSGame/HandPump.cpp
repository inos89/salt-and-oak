#include "HandPump.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "FPSGame.h"
#include "HoldFloodSystem.h"
#include "UObject/ConstructorHelpers.h"

AHandPump::AHandPump()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	const auto AddBox = [&](const FString& Name, USceneComponent* Parent, FVector Loc, FVector Scale, FRotator Rot = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(*Name);
		Mesh->SetupAttachment(Parent);
		Mesh->SetRelativeLocation(Loc);
		Mesh->SetRelativeRotation(Rot);
		Mesh->SetRelativeScale3D(Scale);
		if (CubeMesh.Succeeded())
		{
			Mesh->SetStaticMesh(CubeMesh.Object);
		}
		return Mesh;
	};

	// Base + vertical pump barrel
	AddBox(TEXT("PumpBase"), Root, FVector(0.f, 0.f, 12.f), FVector(0.8f, 0.8f, 0.24f));
	UStaticMeshComponent* Barrel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PumpBarrel"));
	Barrel->SetupAttachment(Root);
	Barrel->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	Barrel->SetRelativeScale3D(FVector(0.35f, 0.35f, 0.95f));
	if (CylinderMesh.Succeeded())
	{
		Barrel->SetStaticMesh(CylinderMesh.Object);
	}

	// Spout toward the trough (+Y local)
	AddBox(TEXT("PumpSpout"), Root, FVector(0.f, 45.f, 88.f), FVector(0.16f, 0.95f, 0.16f));

	// Lever arm on a pivot above the barrel (rotates around X while pumping)
	LeverPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeverPivot"));
	LeverPivot->SetupAttachment(Root);
	LeverPivot->SetRelativeLocation(FVector(0.f, 0.f, 105.f));
	AddBox(TEXT("PumpLeverArm"), LeverPivot, FVector(0.f, 55.f, 14.f), FVector(0.12f, 1.5f, 0.12f));
	AddBox(TEXT("PumpLeverGrip"), LeverPivot, FVector(0.f, 118.f, 14.f), FVector(0.5f, 0.12f, 0.12f));
}

void AHandPump::BeginPlay()
{
	Super::BeginPlay();

	if (WoodMaterial)
	{
		for (UActorComponent* Comp : GetComponents())
		{
			if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Comp))
			{
				Mesh->SetMaterial(0, WoodMaterial);
			}
		}
	}
}

void AHandPump::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (LeverPhase >= 0.f)
	{
		LeverPhase += DeltaSeconds * 3.2f;
		const float Angle = -38.f * FMath::Sin(FMath::Clamp(LeverPhase, 0.f, PI));
		// Lever swings in the YZ plane around X: rotation component is Roll.
		LeverPivot->SetRelativeRotation(FRotator(0.f, 0.f, Angle));
		if (LeverPhase >= PI)
		{
			LeverPhase = -1.f;
			LeverPivot->SetRelativeRotation(FRotator::ZeroRotator);
		}
	}
}

void AHandPump::OnInteractionCompleted(AActor* Interactor)
{
	LeverPhase = 0.f;

	if (FloodSystem)
	{
		const float Units = PumpRatePerMinute * StrokeSeconds * FloodSystem->TimeScale / 60.f;
		FloodSystem->PumpStroke(Units);
	}
	else
	{
		UE_LOG(LogFPSGame, Warning, TEXT("HandPump: stroke by %s but no FloodSystem assigned"), Interactor ? *Interactor->GetName() : TEXT("nullptr"));
	}
}
