#include "LazaretDoor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "FPSGame.h"
#include "UObject/ConstructorHelpers.h"

ALazaretDoor::ALazaretDoor()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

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

	// Frame at the hinge origin: hinge jamb, far jamb, lintel, high threshold (combing).
	AddBox(TEXT("JambHinge"), Root, FVector(0.f, 0.f, 102.f), FVector(0.18f, 0.24f, 2.04f));
	AddBox(TEXT("JambFar"), Root, FVector(-98.f, 0.f, 102.f), FVector(0.18f, 0.24f, 2.04f));
	AddBox(TEXT("Lintel"), Root, FVector(-49.f, 0.f, 208.f), FVector(1.15f, 0.24f, 0.18f));
	AddBox(TEXT("Threshold"), Root, FVector(-49.f, 0.f, 5.f), FVector(1.15f, 0.34f, 0.1f));

	// Door panel hangs on the hinge pivot (panel extends -X when closed).
	DoorPivot = CreateDefaultSubobject<USceneComponent>(TEXT("DoorPivot"));
	DoorPivot->SetupAttachment(Root);
	DoorPivot->SetRelativeLocation(FVector(0.f, 0.f, 102.f));

	AddBox(TEXT("DoorPanel"), DoorPivot, FVector(-45.f, 0.f, 0.f), FVector(0.9f, 0.06f, 1.95f));
	// Vertical planks proud of the front face (-Y)
	for (int32 i = 0; i < 4; ++i)
	{
		AddBox(*FString::Printf(TEXT("DoorPlank_%d"), i), DoorPivot, FVector(-14.f - i * 21.f, -4.f, 0.f), FVector(0.17f, 0.03f, 1.9f));
	}
	// Horizontal ledges on the outside
	AddBox(TEXT("DoorLedgeTop"), DoorPivot, FVector(-45.f, -5.f, 62.f), FVector(0.92f, 0.04f, 0.16f));
	AddBox(TEXT("DoorLedgeBottom"), DoorPivot, FVector(-45.f, -5.f, -62.f), FVector(0.92f, 0.04f, 0.16f));
	// Wrought strap hinges
	AddBox(TEXT("DoorHingeTop"), DoorPivot, FVector(-30.f, -6.f, 68.f), FVector(0.6f, 0.03f, 0.1f));
	AddBox(TEXT("DoorHingeBottom"), DoorPivot, FVector(-30.f, -6.f, -68.f), FVector(0.6f, 0.03f, 0.1f));
}

void ALazaretDoor::BeginPlay()
{
	Super::BeginPlay();

	if (WoodMaterial || IronMaterial)
	{
		for (UActorComponent* Comp : GetComponents())
		{
			if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Comp))
			{
				const FString Name = Mesh->GetName();
				if (IronMaterial && (Name.Contains(TEXT("Hinge"))))
				{
					Mesh->SetMaterial(0, IronMaterial);
				}
				else if (WoodMaterial)
				{
					Mesh->SetMaterial(0, WoodMaterial);
				}
			}
		}
	}
}

void ALazaretDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	CurrentAngle = FMath::FInterpTo(CurrentAngle, TargetAngle, DeltaSeconds, 3.5f);
	DoorPivot->SetRelativeRotation(FRotator(0.f, CurrentAngle, 0.f));
}

FText ALazaretDoor::GetInteractionPrompt() const
{
	switch (RepairStage)
	{
	case 0: return FText::FromString(TEXT("Топором по косяку — расшатать дверь"));
	case 1: return FText::FromString(TEXT("Дёрнуть дверь на себя"));
	default: return FText::GetEmpty();
	}
}

float ALazaretDoor::GetInteractionDuration() const
{
	switch (RepairStage)
	{
	case 0: return 2.5f;
	case 1: return 1.5f;
	default: return 0.f;
	}
}

void ALazaretDoor::OnInteractionCompleted(AActor* Interactor)
{
	if (RepairStage == 0)
	{
		UE_LOG(LogFPSGame, Log, TEXT("Lazaret door: axe on the swollen jamb, door rattles and gives a finger-width"));
		TargetAngle = 8.f;
	}
	else if (RepairStage == 1)
	{
		UE_LOG(LogFPSGame, Log, TEXT("Lazaret door: pulled open with a shriek of rusty hinges. Henrik (hoarse): \"Отступи от двери... засов сгнил, просто дерни на себя — но осторожно, петли скрипят.\""));
		TargetAngle = 102.f;
	}
	++RepairStage;
}
