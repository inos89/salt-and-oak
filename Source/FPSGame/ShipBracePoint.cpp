#include "ShipBracePoint.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "FPSGame.h"
#include "UObject/ConstructorHelpers.h"

AShipBracePoint::AShipBracePoint()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	const auto AddMesh = [&](const FString& Name, USceneComponent* Parent, UStaticMesh* Mesh, FVector Loc, FVector Scale, FRotator Rot)
	{
		UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(*Name);
		Comp->SetupAttachment(Parent);
		Comp->SetRelativeLocation(Loc);
		Comp->SetRelativeRotation(Rot);
		Comp->SetRelativeScale3D(Scale);
		if (Mesh)
		{
			Comp->SetStaticMesh(Mesh);
		}
		return Comp;
	};

	UStaticMesh* Cube = CubeMesh.Succeeded() ? CubeMesh.Object : nullptr;
	UStaticMesh* Cyl = CylinderMesh.Succeeded() ? CylinderMesh.Object : nullptr;

	// Base post + crossbar (always visible): reads as a shoring frame / mast bandage station.
	AddMesh(TEXT("BracePost"), Root, Cube, FVector(0.f, 0.f, 110.f), FVector(0.2f, 0.2f, 2.2f), FRotator::ZeroRotator);
	AddMesh(TEXT("BraceCrossbar"), Root, Cube, FVector(0.f, 0.f, 205.f), FVector(0.26f, 1.5f, 0.18f), FRotator::ZeroRotator);

	// Step meshes: oak shore, wet-rope wraps, iron staple/wedge. Shown as work completes.
	StepMeshA = AddMesh(TEXT("StepShore"), Root, Cube, FVector(10.f, 0.f, 105.f), FVector(0.16f, 0.16f, 2.2f), FRotator(0.f, 0.f, -9.f));
	StepMeshB = AddMesh(TEXT("StepRopeWrap"), Root, Cyl, FVector(0.f, 0.f, 138.f), FVector(0.085f, 0.085f, 1.55f), FRotator(0.f, 90.f, 0.f));
	StepMeshC = AddMesh(TEXT("StepStaple"), Root, Cube, FVector(0.f, 0.f, 168.f), FVector(0.5f, 0.24f, 0.12f), FRotator::ZeroRotator);
}

void AShipBracePoint::BeginPlay()
{
	Super::BeginPlay();

	for (UActorComponent* Comp : GetComponents())
	{
		if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Comp))
		{
			if (Mesh == StepMeshB)
			{
				if (RopeMaterial)
				{
					Mesh->SetMaterial(0, RopeMaterial);
				}
				else if (WoodMaterial)
				{
					Mesh->SetMaterial(0, WoodMaterial);
				}
			}
			else if (WoodMaterial)
			{
				Mesh->SetMaterial(0, WoodMaterial);
			}
		}
	}

	RefreshStepVisuals();
}

void AShipBracePoint::RefreshStepVisuals()
{
	StepMeshA->SetVisibility(CompletedSteps >= 1);
	StepMeshB->SetVisibility(CompletedSteps >= 2);
	StepMeshC->SetVisibility(BraceKind == 0 && CompletedSteps >= 3);
}

FText AShipBracePoint::GetInteractionPrompt() const
{
	if (IsComplete())
	{
		return FText::FromString(TEXT("Укреплено — держит"));
	}

	if (BraceKind == 0)
	{
		switch (CompletedSteps)
		{
		case 0: return FText::FromString(TEXT("Взять рифы на гроте"));
		case 1: return FText::FromString(TEXT("Затянуть аварийную шину мокрым канатом"));
		default: return FText::FromString(TEXT("Закрепить скобу на шине мачты"));
		}
	}

	switch (CompletedSteps)
	{
	case 0: return FText::FromString(TEXT("Укрепить переборку лазарета дубовым упором"));
	default: return FText::FromString(TEXT("Подклинить стойку у лазарета"));
	}
}

float AShipBracePoint::GetInteractionDuration() const
{
	if (IsComplete())
	{
		return 0.f;
	}

	if (BraceKind == 0)
	{
		switch (CompletedSteps)
		{
		case 0: return 3.5f;
		case 1: return 4.5f;
		default: return 3.5f;
		}
	}

	return CompletedSteps == 0 ? 4.5f : 3.f;
}

void AShipBracePoint::OnInteractionCompleted(AActor* Interactor)
{
	if (IsComplete())
	{
		return;
	}

	++CompletedSteps;
	RefreshStepVisuals();
	if (BraceKind == 0)
	{
		UE_LOG(LogFPSGame, Log, TEXT("Rigging brace step %d/%d done%s"), CompletedSteps, GetRequiredSteps(),
			IsComplete() ? TEXT(" — shroud secured, rig saved") : TEXT(""));
	}
	else
	{
		UE_LOG(LogFPSGame, Log, TEXT("Lazaret brace step %d/%d done%s"), CompletedSteps, GetRequiredSteps(),
			IsComplete() ? TEXT(" — bulkhead shored against storm heel") : TEXT(""));
	}
}
